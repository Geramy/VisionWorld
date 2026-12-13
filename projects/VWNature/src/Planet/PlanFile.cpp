#include <VWNature/Planet/PlanFile.hpp>

#include "ArmList.hpp"
#include "PlanSteps.hpp"
#include "RingLayer.hpp"
#include "ShareOut.hpp"
#include "WaterWays.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace vw::nature {
namespace {

// The head: what it is, the recipe, the size, the number of arms, the seed, the check sum.
constexpr std::uint64_t kName = 0x316E'616C'5057'56ULL;  // "VWPlan1"
constexpr std::size_t kHeadBytes = 36;
constexpr std::uint32_t kLargestQuarter = 4'096;
// The longest ring has four quarters.
static_assert(2 * 4 * kLargestQuarter <= CellWays::kMostInTwoRings + 1);
constexpr std::uint32_t kMostArms = 1U << 20;

constexpr auto kWarmthSteps = 2.0;

constexpr auto* kDamaged = "The plan of the planet is damaged.";

/// Heights, warmth, rain, lakes and the water of rivers.
constexpr std::uint32_t kLayers = 5;
/// Then follow the ways of the water, and one part with the arms of deltas.
constexpr std::uint32_t kFirstOfWays = kLayers * RingLayer::kBands;
constexpr std::uint32_t kParts = kFirstOfWays + WaterWays::kBands + 1;

using Layer = std::vector<std::int32_t>;

struct Head {
    std::uint32_t recipe = 0;
    std::uint32_t quarter = 0;
    std::uint32_t arms = 0;
    std::uint64_t seed = 0;
};

void append(std::vector<std::byte>& bytes, std::uint64_t value, int count) {
    for (auto i = 0; i < count; ++i) {
        bytes.push_back(static_cast<std::byte>(value >> (8 * i)));
    }
}

std::uint64_t take(std::span<const std::byte>& bytes, std::size_t count) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < count; ++i) {
        value |= std::uint64_t{static_cast<std::uint8_t>(bytes[i])} << (8 * i);
    }
    bytes = bytes.subspan(count);
    return value;
}

/// FNV-1a.
std::uint64_t check_of(std::span<const std::byte> bytes) {
    std::uint64_t sum = 0xCBF2'9CE4'8422'2325U;
    for (const auto byte : bytes) {
        sum = (sum ^ static_cast<std::uint64_t>(byte)) * 0x0000'0100'0000'01B3U;
    }
    return sum;
}

template <typename Turn>
Layer turned(const std::vector<float>& values, Turn turn) {
    Layer steps;
    steps.reserve(values.size());
    for (const auto value : values) {
        steps.push_back(static_cast<std::int32_t>(turn(static_cast<double>(value))));
    }
    return steps;
}

/// What `turn` makes of the steps.
template <typename Code, typename Turn>
CodedCells<Code> coded(const Layer& steps, Turn turn) {
    const auto [least, most] = std::ranges::minmax(steps);
    if (std::int64_t{most} - least > std::numeric_limits<Code>::max()) {
        throw std::runtime_error(kDamaged);
    }
    std::vector<float> numbers;
    for (auto step = least; step <= most; ++step) {
        numbers.push_back(static_cast<float>(turn(step)));
    }
    std::vector<Code> codes(steps.size());
    std::ranges::transform(steps, codes.begin(), [&](auto step) { return static_cast<Code>(step - least); });
    return {std::move(codes), std::move(numbers)};
}

/// The same where most are 0.
template <typename Turn>
FewCells<float> few(const Layer& steps, Turn turn) {
    return {static_cast<std::uint32_t>(steps.size()), 0.0F,
            [&](std::uint32_t cell) { return static_cast<float>(turn(steps[cell])); }};
}

std::vector<std::span<const std::byte>> take_parts(std::span<const std::byte> bytes) {
    if (bytes.size() < std::size_t{kParts} * 4) {
        throw std::runtime_error(kDamaged);
    }
    auto sizes = bytes.first(std::size_t{kParts} * 4);
    bytes = bytes.subspan(sizes.size());
    std::vector<std::span<const std::byte>> parts;
    while (!sizes.empty()) {
        const auto size = take(sizes, 4);
        if (size > bytes.size()) {
            throw std::runtime_error(kDamaged);
        }
        parts.push_back(bytes.first(size));
        bytes = bytes.subspan(size);
    }
    return parts;
}

Head take_head(std::span<const std::byte>& bytes, PlanFile::Mark& mark) {
    if (bytes.size() < kHeadBytes || take(bytes, 8) != kName) {
        throw std::runtime_error("This is no plan of a planet.");
    }
    Head head;
    head.recipe = static_cast<std::uint32_t>(take(bytes, 4));
    head.quarter = static_cast<std::uint32_t>(take(bytes, 4));
    head.arms = static_cast<std::uint32_t>(take(bytes, 4));
    head.seed = take(bytes, 8);
    mark = {head.recipe, take(bytes, 8)};
    if (head.recipe != PlanFile::kRecipe) {
        throw std::runtime_error("The plan of the planet belongs to another version of the program.");
    }
    if (head.quarter < 2 || head.quarter > kLargestQuarter || head.arms > kMostArms) {
        throw std::runtime_error(kDamaged);
    }
    return head;
}

}  // namespace

std::vector<std::byte> PlanFile::write(const PlanetPlan& plan) {
    const auto& rings = plan.rings;
    std::array<Layer, kLayers> layers{
        turned(plan.height, plan_steps::of_height),
        turned(plan.warmth, [](double degrees) { return std::lround(degrees * kWarmthSteps); }),
        turned(plan.rain,
               [](double metres) { return plan_steps::of_amount(metres, plan_steps::kLeastRain); }),
        turned(plan.lake, [](double metres) { return std::lround(metres); }),
        turned(plan.river,
               [](double water) { return plan_steps::of_amount(water, plan_steps::kLeastRiver); })};

    std::vector<std::vector<std::byte>> parts(kParts);
    for (std::uint32_t part = 0; part < kFirstOfWays; ++part) {
        BitPacker packer;
        RingLayer::write(packer, rings, part % RingLayer::kBands, layers[part / RingLayer::kBands]);
        parts[part] = packer.finish();
    }
    for (std::uint32_t band = 0; band < WaterWays::kBands; ++band) {
        BitPacker packer;
        WaterWays::write(packer, rings, band, layers.front(), plan.below);
        parts[kFirstOfWays + band] = packer.finish();
    }
    parts.back() = ArmList::write(plan.arms);

    std::vector<std::byte> body;
    for (const auto& part : parts) {
        append(body, part.size(), 4);
    }
    for (const auto& part : parts) {
        body.insert(body.end(), part.begin(), part.end());
    }
    std::vector<std::byte> bytes;
    bytes.reserve(kHeadBytes + body.size());
    append(bytes, kName, 8);
    append(bytes, kRecipe, 4);
    append(bytes, rings.quarter(), 4);
    append(bytes, plan.arms.size(), 4);
    append(bytes, plan.seed, 8);
    append(bytes, check_of(body), 8);
    bytes.insert(bytes.end(), body.begin(), body.end());
    return bytes;
}

KeptPlan PlanFile::read(std::span<const std::byte> bytes) {
    Mark mark;
    const auto head = take_head(bytes, mark);
    if (check_of(bytes) != mark.check) {
        throw std::runtime_error(kDamaged);
    }
    const auto parts = take_parts(bytes);
    Rings rings{head.quarter};

    // One after the other, as each takes more room here than in the end.
    Layer steps(rings.cells());
    const auto read_layer = [&](std::uint32_t layer) -> const Layer& {
        share_out(RingLayer::kBands, [&](std::uint32_t band) {
            BitUnpacker unpacker{parts[layer * RingLayer::kBands + band]};
            RingLayer::read(unpacker, rings, band, steps);
        });
        return steps;
    };
    auto height = coded<std::uint16_t>(read_layer(0), plan_steps::height);
    // While the heights are there.
    CellWays below{rings.cells()};
    share_out(WaterWays::kBands, [&](std::uint32_t band) {
        BitUnpacker unpacker{parts[kFirstOfWays + band]};
        WaterWays::read(unpacker, rings, band, steps, below);
    });
    auto warmth = coded<std::uint8_t>(
        read_layer(1), [](std::int32_t step) { return static_cast<double>(step) / kWarmthSteps; });
    auto rain = coded<std::uint8_t>(
        read_layer(2), [](std::int32_t step) { return plan_steps::amount(step, plan_steps::kLeastRain); });
    auto lake = few(read_layer(3), [](std::int32_t step) { return step; });
    auto river = few(read_layer(4),
                     [](std::int32_t step) { return plan_steps::amount(step, plan_steps::kLeastRiver); });
    std::vector<PlanetPlan::Arm> arms(head.arms);
    ArmList::read(parts.back(), arms);
    return {.seed = head.seed,
            .rings = std::move(rings),
            .height = std::move(height),
            .warmth = std::move(warmth),
            .rain = std::move(rain),
            .lake = std::move(lake),
            .river = std::move(river),
            .below = std::move(below),
            .arms = std::move(arms)};
}

PlanFile::Mark PlanFile::mark(std::span<const std::byte> bytes) {
    Mark mark;
    static_cast<void>(take_head(bytes, mark));
    return mark;
}

}  // namespace vw::nature
