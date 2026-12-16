#include "AmdInside.hpp"

#include <atomic>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iterator>
#include <thread>
#include <utility>

namespace vw::physics {
namespace {

/// What is not there by then comes too late.
constexpr std::chrono::milliseconds kLatest{50};

constexpr int kKernelObject = 22;
constexpr int kKernelGroupBytes = 13;
constexpr int kKernelPrivateBytes = 14;

/// The first 32 bits of a packet: launch, wait for those before, what to look at anew
/// before it and what to hand out after it, in one dimension.
enum class Reach : std::uint32_t { Nothing = 0, Chip = 1, Everybody = 2 };
[[nodiscard]] constexpr std::uint32_t head(bool waits, Reach before, Reach after) {
    return 2U | (waits ? 1U << 8U : 0U) | static_cast<std::uint32_t>(before) << 9U |
           static_cast<std::uint32_t>(after) << 11U | 1U << 16U;
}

}  // namespace

AmdDriver::AmdDriver(std::string folder, std::string chip) : inside_(std::make_unique<Inside>()) {
    inside_->folder = std::move(folder);
    inside_->chip = std::move(chip);
    inside_->is_ready = inside_->open();
}

AmdDriver::~AmdDriver() {
    if (inside_->queue != nullptr) {
        inside_->hsa.end_queue(inside_->queue);
    }
}

bool AmdDriver::is_ready() const { return inside_->is_ready; }

ChipMemory AmdDriver::take(std::size_t bytes, MemoryUse use) {
    const auto& in = *inside_;
    auto* data = in.take(use == MemoryUse::ToProcessor ? in.shared_pool : in.own_pool, bytes);
    return {data, data != nullptr ? bytes : 0, reinterpret_cast<std::uint64_t>(data), 0};
}

void AmdDriver::give_back(const ChipMemory& memory) { inside_->hsa.give_back(memory.data); }

KernelId AmdDriver::load(std::string_view name) {
    auto& in = *inside_;
    const std::string kernel{name};
    std::ifstream file(in.folder + "/" + kernel + "." + in.chip + ".hsaco", std::ios::binary);
    const auto& bytes = in.codes.emplace_back(std::istreambuf_iterator<char>(file),
                                              std::istreambuf_iterator<char>());
    Hsa::Handle reader;
    Hsa::Handle program;
    Hsa::Handle symbol;
    Inside::Kernel found;
    if (bytes.empty() || in.hsa.make_reader(bytes.data(), bytes.size(), &reader) != 0 ||
        in.hsa.make_program(1, 0, nullptr, &program) != 0 ||
        in.hsa.load(program, in.agent, reader, nullptr, nullptr) != 0 ||
        in.hsa.freeze(program, nullptr) != 0 ||
        in.hsa.find(program, (kernel + ".kd").c_str(), &in.agent, &symbol) != 0 ||
        in.hsa.kernel_info(symbol, kKernelObject, &found.object) != 0 ||
        in.hsa.kernel_info(symbol, kKernelGroupBytes, &found.group_bytes) != 0 ||
        in.hsa.kernel_info(symbol, kKernelPrivateBytes, &found.private_bytes) != 0) {
        return KernelId::None;
    }
    in.kernels.push_back(found);
    return static_cast<KernelId>(in.kernels.size() - 1);
}

void AmdDriver::launch(KernelId kernel, std::span<const ChipMemory> memory, const Workgroups& groups,
                       Order order) {
    auto& in = *inside_;
    if (memory.size() > Inside::kMostMemory || in.next - in.first >= Inside::kMostLaunches) {
        in.has_failed = true;
        return;
    }
    Inside::Arguments addresses{};
    for (std::size_t i = 0; i < memory.size(); ++i) {
        addresses[i] = memory[i].address;
    }
    auto& arguments = in.arguments[in.next & (Inside::kMostLaunches - 1)];
    std::memcpy(&arguments, &addresses, sizeof addresses);
    const auto& found = in.kernels[static_cast<std::size_t>(kernel)];
    const bool waits = order == Order::AfterAll;
    const auto before = in.next == in.first ? Reach::Everybody
                        : waits             ? Reach::Chip
                                            : Reach::Nothing;
    // Nothing looks at packets before the doorbell rings in send().
    in.packet(in.next) = {head(waits, before, Reach::Chip),
                          {static_cast<std::uint16_t>(groups.lanes), 1, 1},
                          0,
                          {groups.count * groups.lanes, 1, 1},
                          found.private_bytes,
                          found.group_bytes,
                          found.object,
                          &arguments,
                          0,
                          {}};
    ++in.next;
}

void AmdDriver::send() {
    auto& in = *inside_;
    if (in.has_failed || in.next == in.first) {
        in.next = in.first;
        return;
    }
    auto& first = in.packet(in.first);
    auto& last = in.packet(in.next - 1);
    in.hsa.set_signal(in.began, 1);
    in.hsa.set_signal(in.ended, 1);
    in.is_single = &first == &last;
    first.done = in.began;
    const bool last_beside = !in.is_single && (last.head & (1U << 8U)) == 0U;
    if (last_beside && in.next - in.first < Inside::kMostLaunches) {
        // Let concurrent `Order::Beside` dispatches overlap, then fence completion cleanly.
        auto& fence = in.packet(in.next);
        fence = {};
        fence.head = 3U | (1U << 8U) | (static_cast<std::uint32_t>(Reach::Everybody) << 11U);
        fence.done = in.ended;
        ++in.next;
    } else {
        last.done = in.ended;
        last.head = head(true, in.is_single ? Reach::Everybody : Reach::Chip, Reach::Everybody);
    }
    // What the processor wrote into the chip's memory may still be under way.
    std::atomic_thread_fence(std::memory_order_seq_cst);
    if (in.flush.memory != nullptr) {
        *const_cast<volatile std::uint32_t*>(in.flush.memory) = 1;
    }
    in.hsa.set_write_index(in.queue, in.next);
    in.hsa.set_signal(in.queue->doorbell, static_cast<std::int64_t>(in.next - 1));
    in.first = in.next;
}

bool AmdDriver::is_idle() const { return inside_->hsa.signal(inside_->ended) < 1; }

bool AmdDriver::finish() {
    const auto until = std::chrono::steady_clock::now() + kLatest;
    while (!is_idle()) {
        if (inside_->has_failed || std::chrono::steady_clock::now() > until) {
            return false;
        }
        std::this_thread::yield();
    }
    return !std::exchange(inside_->has_failed, false);
}

double AmdDriver::milliseconds() const {
    const auto& in = *inside_;
    if (!is_idle()) {
        return 0.0;
    }
    const auto stamps = [](Hsa::Handle signal) {
        Hsa::Signal all;
        std::memcpy(&all, reinterpret_cast<const void*>(signal.handle), sizeof all);
        return all;
    };
    const auto last = stamps(in.ended);
    const auto start = in.is_single ? last.start : stamps(in.began).start;
    return last.end > start ? static_cast<double>(last.end - start) * in.milliseconds_per_tick
                            : 0.0;
}

}  // namespace vw::physics
