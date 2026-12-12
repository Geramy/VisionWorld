#include <VWClient/Debug/ScriptedMap.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace vw::client {
namespace {

enum class On { SmallMap, LargeMap, FirstOption };

/// A pinch, or two, that began while looking at a spot of a map. The first hand moves to
/// the right, or the second one away from the first.
struct Step {
    float begin;
    float end;
    On on;
    MapPoint spot;
    float metres_right = 0.0F;
    /// How far the hands are apart at the beginning and at the end. 0 for one hand.
    float apart_from = 0.0F;
    float apart_to = 0.0F;
};

constexpr std::array kScript{
    Step{5.8F, 6.0F, On::SmallMap, {}},
    Step{7.8F, 8.0F, On::SmallMap, {}},
    Step{9.0F, 9.8F, On::SmallMap, {}},
    Step{11.0F, 11.2F, On::FirstOption, {}},
    Step{12.0F, 14.0F, On::LargeMap, {0.3F, 0.1F}, -0.2F},
    Step{15.0F, 17.0F, On::LargeMap, {}, 0.0F, 0.2F, 0.6F},
    Step{18.0F, 20.0F, On::LargeMap, {}, 0.0F, 0.6F, 0.1F},
    Step{21.0F, 23.0F, On::LargeMap, {}, 0.0F, 0.6F, 0.1F},
    Step{24.8F, 26.0F, On::LargeMap, {-0.4F, -0.2F}},
    Step{28.0F, 28.2F, On::LargeMap, LargeMap::kClosingMark},
};

Ray look_at(const RoundTarget& target, const MapPoint& spot, const HeadPose& head) {
    const auto towards = [&](float centre, float right, float up, float eye) {
        return centre + right * spot.right + up * spot.up - eye;
    };
    const auto x = towards(target.centre.x(), target.right.x(), target.up.x(), head.x);
    const auto y = towards(target.centre.y(), target.right.y(), target.up.y(), head.y);
    const auto z = towards(target.centre.z(), target.right.z(), target.up.z(), head.z);
    const auto length = std::hypot(x, y, z);
    return {{head.x, head.y, head.z}, {x / length, y / length, z / length}};
}

}  // namespace

ScriptedMap::ScriptedMap(HandReader& hands)
    : hands_(hands), is_on_([NSUserDefaults.standardUserDefaults boolForKey:@"ScriptedMap"]) {}

void ScriptedMap::advance(float seconds, const std::optional<RoundTarget>& small,
                          const LargeMap& large, const HeadPose& head,
                          const std::optional<OptionsMoment>& options) {
    if (is_on_) {
        now_ += seconds;
        hands_.pretend(hold(small, large, head, options));
    }
}

HeldPinches ScriptedMap::hold(const std::optional<RoundTarget>& small, const LargeMap& large,
                              const HeadPose& head, const std::optional<OptionsMoment>& options) {
    const auto step = std::ranges::find_if(
        kScript, [&](const Step& it) { return now_ >= it.begin && now_ < it.end; });
    if (step == kScript.end()) {
        return {};
    }
    const auto number = static_cast<std::size_t>(std::distance(kScript.begin(), step)) + 1;
    if (std::exchange(step_, number) != number) {
        last_number_ += 2;
    }
    const auto progress = (now_ - step->begin) / (step->end - step->begin);
    auto target = step->on == On::SmallMap ? small.value_or(large.target()) : large.target();
    if (step->on == On::FirstOption && options) {
        const auto row = options->board.row(0);
        target = {row.centre, row.right, row.up};
    }
    const Pinch first{last_number_, head.x + step->metres_right * progress, head.y - 0.4F,
                      head.z - 0.3F, look_at(target, step->spot, head)};
    if (step->apart_from == 0.0F) {
        return {.walking = first, .other = std::nullopt};
    }
    auto second = first;
    ++second.number;
    second.x += std::lerp(step->apart_from, step->apart_to, progress);
    return {.walking = first, .other = second};
}

}  // namespace vw::client
