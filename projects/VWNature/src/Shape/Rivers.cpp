#include <VWNature/Shape/Rivers.hpp>

#include <VWNature/Shape/ExactMath.hpp>
#include <VWNature/Shape/Lakes.hpp>
#include <VWNature/Shape/RiverCourse.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::nature {
namespace {

/// How wide the banks are, beyond the water.
double bank(double half_width) {
    return 8.0 + 2.2 * std::min(half_width, 42.0);
}

/// A place seen from a reach.
struct Beside {
    double away;
    double half_width;
    double level;
};

/// Up to here banks keep the water in, also where the land beside them is lower.
constexpr auto kFirmBank = 0.7;

struct Shape {
    /// What the land is meant to be here.
    double height;
    /// How much the land as it was counts, from 0 in the water to 1 where the banks end.
    double higher_land;
    double lower_land;
};

Beside beside(const Rivers::Reach& reach, double x, double z) {
    const auto way_x = double{reach.next_x} - double{reach.x};
    const auto way_z = double{reach.next_z} - double{reach.z};
    const auto long_squared = way_x * way_x + way_z * way_z;
    const auto along = long_squared > 0.0
                           ? std::clamp(((x - double{reach.x}) * way_x +
                                         (z - double{reach.z}) * way_z) / long_squared, 0.0, 1.0)
                           : 0.0;
    const auto away = exact::length(x - double{reach.x} - along * way_x,
                                    z - double{reach.z} - along * way_z);
    return {away, exact::mix(double{reach.half_width}, double{reach.next_half_width}, along),
            exact::mix(double{reach.level}, double{reach.next_level}, along)};
}

Shape shape(const Rivers::Reach& reach, double x, double z) {
    const auto [away, half_width, level] = beside(reach, x, z);
    if (away < half_width) {
        const auto share = away / half_width;
        return {level - Rivers::depth(half_width) * (1.0 - share * share), 0.0, 0.0};
    }
    const auto beyond = (away - half_width) / bank(half_width);
    return {level + 0.6 * std::min(beyond, 1.0), exact::step(0.0, 1.0, beyond),
            exact::step(kFirmBank, 1.0, beyond)};
}

}  // namespace

Rivers::Rivers(const Relief& relief, const Drainage& drainage)
    : Rivers(relief, [&] {
          auto reaches = RiverCourse{relief, drainage}.draw();
          Lakes{relief, drainage}.join(reaches);
          return reaches;
      }()) {}

Rivers::Rivers(const Relief& relief, std::vector<Reach> reaches)
    : corner_x_(relief.corner_x),
      corner_z_(relief.corner_z),
      patches_per_side_(static_cast<std::size_t>(static_cast<double>(relief.heights.side()) *
                                                 relief.cell_metres / kPatchMetres) +
                        1),
      reaches_(std::move(reaches)) {
    index_reaches();
}

void Rivers::index_reaches() {
    const auto last = static_cast<double>(patches_per_side_ - 1);
    const auto patch_of = [&](double metres) {
        return static_cast<std::size_t>(std::clamp(std::floor(metres / kPatchMetres), 0.0, last));
    };
    const auto for_each_patch = [&](const Reach& reach, const auto& act) {
        const auto widest = double{std::max(reach.half_width, reach.next_half_width)};
        const auto around = widest + bank(widest);
        const auto [left, right] = std::minmax({double{reach.x}, double{reach.next_x}});
        const auto [near, far] = std::minmax({double{reach.z}, double{reach.next_z}});
        for (auto z = patch_of(near - around); z <= patch_of(far + around); ++z) {
            for (auto x = patch_of(left - around); x <= patch_of(right + around); ++x) {
                act(z * patches_per_side_ + x);
            }
        }
    };
    first_of_patch_.assign(patches_per_side_ * patches_per_side_ + 1, 0);
    for (const auto& reach : reaches_) {
        for_each_patch(reach, [&](std::size_t patch) { ++first_of_patch_[patch + 1]; });
    }
    for (std::size_t patch = 1; patch < first_of_patch_.size(); ++patch) {
        first_of_patch_[patch] += first_of_patch_[patch - 1];
    }
    near_patch_.resize(first_of_patch_.back());
    auto next = first_of_patch_;
    for (std::uint32_t i = 0; i < reaches_.size(); ++i) {
        for_each_patch(reaches_[i], [&](std::size_t patch) { near_patch_[next[patch]++] = i; });
    }
}

std::span<const std::uint32_t> Rivers::near(double from_corner_x, double from_corner_z) const {
    const auto column = std::floor(from_corner_x / kPatchMetres);
    const auto row = std::floor(from_corner_z / kPatchMetres);
    const auto end = static_cast<double>(patches_per_side_);
    if (column < 0.0 || row < 0.0 || column >= end || row >= end) {
        return {};
    }
    const auto patch =
        static_cast<std::size_t>(row) * patches_per_side_ + static_cast<std::size_t>(column);
    return std::span{near_patch_}.subspan(first_of_patch_[patch],
                                          first_of_patch_[patch + 1] - first_of_patch_[patch]);
}

double Rivers::cut(double x, double z, double ground) const {
    const auto from_x = x - corner_x_;
    const auto from_z = z - corner_z_;
    const auto reaches = near(from_x, from_z);

    // First fill what lies too low beside any river, then cut them all.
    auto filled = ground;
    for (const auto i : reaches) {
        const auto bank = shape(reaches_[i], from_x, from_z);
        filled = std::max(filled, exact::mix(bank.height, ground, bank.lower_land));
    }
    auto cut = filled;
    for (const auto i : reaches) {
        const auto bank = shape(reaches_[i], from_x, from_z);
        cut = std::min(cut, exact::mix(bank.height, filled, bank.higher_land));
    }
    return cut;
}

std::optional<double> Rivers::level_at(double x, double z, double beyond, double narrowest) const {
    const auto from_x = x - corner_x_;
    const auto from_z = z - corner_z_;
    // Where rivers meet, the level goes smoothly from one to the other.
    auto total = 0.0;
    auto sum = 0.0;
    auto is_wide = false;
    for (const auto i : near(from_x, from_z)) {
        const auto [away, half_width, level] = beside(reaches_[i], from_x, from_z);
        const auto reach = std::min(beyond, kFirmBank * bank(half_width));
        if (away >= half_width + reach) {
            continue;
        }
        // A narrow stream still counts, or the river would hang over its deeper bed.
        is_wide = is_wide || 2.0 * half_width >= narrowest;
        const auto inside = away > half_width ? 1.0 - (away - half_width) / reach : 1.0;
        total += inside * inside;
        sum += inside * inside * level;
    }
    return is_wide && total > 0.0 ? std::optional{sum / total} : std::nullopt;
}

std::size_t Rivers::bytes() const {
    return reaches_.size() * sizeof(Reach) +
           (first_of_patch_.size() + near_patch_.size()) * sizeof(std::uint32_t);
}

}  // namespace vw::nature
