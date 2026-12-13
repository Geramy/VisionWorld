#include <VWClientCore/Scene/ThingChoice.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr std::uint8_t kNoRun = 0xFF;

}  // namespace

void ThingChoice::forget() {
    levels_.fill(SceneModels::kNoLevel);
    expire();
}

bool ThingChoice::is_good(const Viewer& viewer) const {
    // Who sees everything a little larger is as someone who stands a little nearer.
    constexpr float kOtherPixels = 0.01F;
    const auto way = viewer.place - viewer_.place;
    return way_left_ > 0.0F && way.x * way.x + way.y * way.y + way.z * way.z < way_left_ * way_left_ &&
           std::abs(viewer.pixels - viewer_.pixels) <= viewer_.pixels * kOtherPixels;
}

void ThingChoice::begin(const Viewer& viewer) {
    viewer_ = viewer;
    way_left_ = 1'000.0F;
    run_count_ = 0;
    run_of_.fill(kNoRun);
}

bool ThingChoice::is_worth_it(std::uint8_t place, const Thing& thing) {
    const auto furthest = thing.longest_side * viewer_.pixels / kSmallestPixels;
    const bool was_drawn = levels_[place] != SceneModels::kNoLevel;
    const bool is_drawn = thing.metres <= furthest * (was_drawn ? SceneModels::kSoon : 1.0F);
    way_left_ = std::min(way_left_, is_drawn ? furthest * SceneModels::kClearly - thing.metres
                                             : thing.metres - furthest * (2.0F - SceneModels::kSoon));
    return is_drawn;
}

void ThingChoice::take(std::uint8_t place, const Thing& thing, const SceneModels& models) {
    if (!is_worth_it(place, thing)) {
        levels_[place] = SceneModels::kNoLevel;
        return;
    }
    constexpr float kNearest = 0.1F;
    const auto metres = std::max(thing.metres - thing.radius, kNearest);
    const auto chosen = models.choose(thing.model, thing.scale * viewer_.pixels, metres, levels_[place]);
    levels_[place] = chosen.level;
    way_left_ = std::min({way_left_, metres - chosen.nearest, chosen.furthest - metres});
    count(place, models.mesh(thing.model, chosen.level));
}

void ThingChoice::count(std::uint8_t place, std::uint32_t mesh) {
    std::size_t run = 0;
    while (run < run_count_ && runs_[run].mesh != mesh) {
        ++run;
    }
    if (run == run_count_) {
        runs_[run_count_++] = {mesh, 0, 0};
    }
    ++runs_[run].count;
    run_of_[place] = static_cast<std::uint8_t>(run);
}

void ThingChoice::finish() {
    std::array<std::uint16_t, kMost> next;
    std::uint16_t first = 0;
    for (std::size_t run = 0; run < run_count_; ++run) {
        runs_[run].first = next[run] = first;
        first = static_cast<std::uint16_t>(first + runs_[run].count);
    }
    for (std::size_t place = 0; place < kMost; ++place) {
        if (run_of_[place] != kNoRun) {
            places_[next[run_of_[place]]++] = static_cast<std::uint8_t>(place);
        }
    }
}

}  // namespace vw::client
