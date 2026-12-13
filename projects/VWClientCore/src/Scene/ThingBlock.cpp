#include <VWClientCore/Scene/ThingBlock.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace vw::client {
namespace {

using avatar::Vector3;

constexpr float kHidden = -std::numeric_limits<float>::infinity();

}  // namespace

void ThingBlock::fill(std::span<const SceneThing> things, const SceneModels& models,
                      std::uint32_t number) {
    filled_ = number;
    count_ = std::min(things.size(), kThings);
    reach_.fill(kHidden);
    for (std::size_t i = 0; i < count_; ++i) {
        const auto& thing = things[i];
        const auto& model = models.at(thing.model);
        const auto sides = model.high - model.low;
        const auto middle = (model.high + model.low) * 0.5F;
        const auto& size = thing.size;
        const Vector3 box{sides.x * size.x, sides.y * size.y, sides.z * size.z};
        const auto at = thing.place + thing.turn.turn(
                                          {middle.x * size.x, middle.y * size.y, middle.z * size.z});
        x_[i] = at.x;
        y_[i] = at.y;
        z_[i] = at.z;
        radius_[i] = std::hypot(box.x, box.y, box.z) / 2.0F;
        reach_[i] = radius_[i];
        length_[i] = std::max({box.x, box.y, box.z});
        scale_[i] = std::max({size.x, size.y, size.z});
        models_[i] = thing.model;
        levels_[i] = SceneModels::kNoLevel;
        instances_[i] = {thing.place, thing.record, thing.turn, size, thing.color};
    }
    fit_around_all();
    place_all();
}

void ThingBlock::stand_at(const SceneStand& cell) {
    if (cell.place == cell_.place && cell.turn == cell_.turn) {
        return;
    }
    cell_ = cell;
    place_all();
}

void ThingBlock::place_all() {
    ++stood_;
    const bool is_turned = !(cell_.turn == avatar::Rotation{});
    for (std::size_t i = 0; i < count_; ++i) {
        auto& placed = placed_[i];
        placed = instances_[i];
        placed.place = is_turned ? cell_.place_of(placed.place) : placed.place + cell_.place;
        if (is_turned) {
            placed.turn = cell_.turn * placed.turn;
        }
    }
}

void ThingBlock::fit_around_all() {
    constexpr auto kFar = std::numeric_limits<float>::max();
    Vector3 low{kFar, kFar, kFar};
    Vector3 high{-kFar, -kFar, -kFar};
    for (std::size_t i = 0; i < count_; ++i) {
        low = {std::min(low.x, x_[i]), std::min(low.y, y_[i]), std::min(low.z, z_[i])};
        high = {std::max(high.x, x_[i]), std::max(high.y, y_[i]), std::max(high.z, z_[i])};
    }
    middle_ = (low + high) * 0.5F;
    whole_ = 0.0F;
    for (std::size_t i = 0; i < count_; ++i) {
        const auto metres = std::hypot(x_[i] - middle_.x, y_[i] - middle_.y, z_[i] - middle_.z);
        whole_ = std::max(whole_, metres + radius_[i]);
    }
}

void ThingBlock::hide(std::size_t place, bool is_hidden, std::uint32_t number) {
    if (is_hidden != this->is_hidden(place)) {
        reach_[place] = is_hidden ? kHidden : radius_[place];
        filled_ = number;
    }
}

std::size_t ThingBlock::find_seen(const CellSight& sight, Places& seen) const {
    if (sight.depth(middle_.x, middle_.y, middle_.z) < -whole_) {
        return 0;
    }
    const auto look = sight;
    const auto share = look.pixels / kSmallestPixels;
    alignas(64) Marks is_seen;
    for (std::size_t i = 0; i < kThings; ++i) {
        const auto depth = look.depth(x_[i], y_[i], z_[i]) + reach_[i];
        const auto x = x_[i] - look.viewer.x;
        const auto y = y_[i] - look.viewer.y;
        const auto z = z_[i] - look.viewer.z;
        const auto covers = length_[i] * share;
        const auto is_large = covers * covers - (x * x + y * y + z * z);
        is_seen[i] = std::min(depth, is_large) >= 0.0F ? 1 : 0;
    }
    return gather(is_seen, seen);
}

bool ThingBlock::is_near(const CellSight& sight, float metres) const {
    const auto way = middle_ - sight.viewer;
    const auto furthest = whole_ + metres;
    return way.x * way.x + way.y * way.y + way.z * way.z <= furthest * furthest;
}

std::size_t ThingBlock::gather(const Marks& marks, Places& places) const {
    std::size_t count = 0;
    for (std::size_t i = 0; i < count_; ++i) {
        places[count] = static_cast<std::uint8_t>(i);
        count += static_cast<std::size_t>(marks[i]);
    }
    return count;
}

std::uint32_t ThingBlock::choose_mesh(std::size_t place, const CellSight& sight,
                                      const SceneModels& models) {
    const auto x = x_[place] - sight.viewer.x;
    const auto y = y_[place] - sight.viewer.y;
    const auto z = z_[place] - sight.viewer.z;
    constexpr float kNearest = 0.1F;
    const auto metres = std::max(std::sqrt(x * x + y * y + z * z) - radius_[place], kNearest);
    auto& level = levels_[place];
    level = models.level(models_[place], scale_[place] * sight.pixels / metres, level);
    return models.mesh(models_[place], level);
}

}  // namespace vw::client
