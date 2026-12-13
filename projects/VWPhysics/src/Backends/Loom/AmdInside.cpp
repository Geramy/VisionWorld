#include "AmdInside.hpp"

namespace vw::physics {
namespace {

constexpr int kAgentName = 0;
constexpr int kAgentKind = 17;
constexpr int kProcessor = 0;
constexpr int kAgentHdpFlush = 0xA00E;
constexpr int kPoolSegment = 0;
constexpr int kPoolFlags = 1;
constexpr std::uint32_t kGlobalSegment = 0;
constexpr std::uint32_t kFineGrained = 2;
constexpr std::uint32_t kCoarseGrained = 4;
constexpr int kAgentClockHertz = 0xA016;

}  // namespace

bool AmdDriver::Inside::find_agents() {
    const auto each = [](Hsa::Handle one, void* context) {
        auto& in = *static_cast<Inside*>(context);
        std::array<char, 64> name{};
        std::uint32_t kind = 0;
        in.hsa.agent_info(one, kAgentName, name.data());
        in.hsa.agent_info(one, kAgentKind, &kind);
        if (kind == kProcessor && in.processor.handle == 0) {
            in.processor = one;
        } else if (in.chip == name.data()) {
            in.agent = one;
        }
        return 0;
    };
    return hsa.each_agent(each, this) == 0 && agent.handle != 0 && processor.handle != 0;
}

Hsa::Handle AmdDriver::Inside::pool_of(Hsa::Handle owner, std::uint32_t kind) const {
    struct Search {
        const Hsa& hsa;
        std::uint32_t kind;
        Hsa::Handle found;
    } search{hsa, kind, {}};
    const auto each = [](Hsa::Handle pool, void* context) {
        auto& in = *static_cast<Search*>(context);
        std::uint32_t segment = 0;
        std::uint32_t flags = 0;
        in.hsa.pool_info(pool, kPoolSegment, &segment);
        in.hsa.pool_info(pool, kPoolFlags, &flags);
        if (segment == kGlobalSegment && (flags & in.kind) != 0 && in.found.handle == 0) {
            in.found = pool;
        }
        return 0;
    };
    hsa.each_pool(owner, each, &search);
    return search.found;
}

void* AmdDriver::Inside::take(Hsa::Handle pool, std::size_t bytes) const {
    constexpr std::size_t kPage = 4096;
    const std::array both{processor, agent};
    void* data = nullptr;
    const auto whole = (bytes + kPage - 1) / kPage * kPage;
    return hsa.take(pool, whole, 0, &data) == 0 && hsa.allow(2, both.data(), nullptr, data) == 0
               ? data
               : nullptr;
}

bool AmdDriver::Inside::open() {
    if (!hsa.open() || !find_agents()) {
        return false;
    }
    shared_pool = pool_of(processor, kFineGrained);
    own_pool = pool_of(agent, kCoarseGrained);
    const auto on_error = [](Hsa::Status, Hsa::Queue*, void* context) {
        static_cast<Inside*>(context)->has_failed = true;
    };
    std::uint64_t hertz = 0;
    hsa.agent_info(agent, kAgentHdpFlush, &flush);
    if (shared_pool.handle == 0 || own_pool.handle == 0 ||
        hsa.agent_info(agent, kAgentClockHertz, &hertz) != 0 || hertz == 0 ||
        hsa.make_queue(agent, kMostLaunches, 1, on_error, this, ~0U, ~0U, &queue) != 0 ||
        hsa.keep_times(queue, 1) != 0 || hsa.make_signal(0, 0, nullptr, &began) != 0 ||
        hsa.make_signal(0, 0, nullptr, &ended) != 0) {
        return false;
    }
    milliseconds_per_tick = 1000.0 / static_cast<double>(hertz);
    arguments = static_cast<Arguments*>(take(own_pool, kMostLaunches * sizeof(Arguments)));
    return arguments != nullptr;
}

}  // namespace vw::physics
