#include <VWClient/Waypoints/WaypointDesk.hpp>

#include <VWClient/Waypoints/WaypointSettings.hpp>
#include <VWClientCore/Options/WaypointOptions.hpp>
#include <VWClientCore/Waypoints/WayToPlace.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace vw::client {
namespace {

constexpr float kDegree = HudSpots::kDegree;
constexpr float kFadeSeconds = 0.3F;
constexpr float kPlacesEvery = 0.5F;
constexpr float kChoiceEvery = 0.25F;
/// Higher and deeper there is no land around a player.
constexpr float kNearMetres = 10'000.0F;

simd_float3 simd(const wire::Vec3& v) { return {v.x(), v.y(), v.z()}; }
wire::Vec3 vec(simd_float3 v) { return {v.x, v.y, v.z}; }

/// From the eyes to a place.
simd_float3 way_to(const wire::WorldPosition& place, const WaypointDesk::Scene& scene) {
    const auto there = scene.world.from(place);
    const auto ground = scene.ground.at(there.x(), there.z());
    // Far away, below the land that is known here, lies other land.
    const bool is_near = ground.is_known && std::abs(there.y()) < kNearMetres;
    return simd(WayToPlace::from(vec(scene.eyes()), place, scene.world,
                                 is_near ? std::optional{std::max(ground.height, scene.ground.sea_level())}
                                         : std::nullopt));
}

/// Only near the player is it known how high the land is.
bool is_behind_land(simd_float3 way, const WaypointDesk::Scene& scene) {
    constexpr float kStepMetres = 12.0F;
    constexpr int kMostSteps = 60;
    /// As high as someone who stands there, so that no small bump counts.
    way.y += 1.8F;
    const auto eyes = scene.eyes();
    const auto metres = simd_length(way);
    const auto steps = std::min(static_cast<int>(metres / kStepMetres), kMostSteps);
    for (int step = 1; step < steps; ++step) {
        const auto at = eyes + way * (static_cast<float>(step) * kStepMetres / metres);
        const auto ground = scene.ground.at(at.x, at.z);
        if (!ground.is_known) {
            return false;
        }
        if (ground.height > at.y) {
            return true;
        }
    }
    return false;
}

WaypointWords::Arrow arrow_for(const std::optional<EdgeArrow::Look>& look) {
    using Arrow = WaypointWords::Arrow;
    if (!look) {
        return Arrow::None;
    }
    constexpr auto kQuarter = std::numbers::pi_v<float> / 4.0F;
    if (std::abs(look->turn) <= kQuarter) {
        return Arrow::Right;
    }
    if (std::abs(look->turn) >= 3.0F * kQuarter) {
        return Arrow::Left;
    }
    return look->turn > 0.0F ? Arrow::Up : Arrow::Down;
}

}  // namespace

WaypointDesk::WaypointDesk(WorldConnection& connection, WaypointLink& link, MapDesk& maps, OptionList& options)
    : finder_(connection, maps), link_(link) {
    WaypointOptions::add(options, {.set_goal = [&maps](const auto& place) { maps.set_mark(place); },
                                   .show_on_map = [&maps](const auto& place) { maps.open_large_map(place); },
                                   .hide = &WaypointSettings::hide});
}

void WaypointDesk::press(PinchClaims& pinches, bool is_menu_open, float seconds) {
    if (is_menu_open) {
        lines_.clear();
    }
    if (const auto held = target(press_.update(pinches, lines_, seconds))) {
        held_ = held;
    }
}

std::optional<HeldWaypoint> WaypointDesk::at(const Ray& look) const {
    return target(WaypointPress::looked_at(look, lines_));
}

std::optional<HeldWaypoint> WaypointDesk::target(const std::optional<WaypointPress::Line>& line) const {
    if (line) {
        const auto place = std::ranges::find(found_.places, line->id, &Waypoint::id);
        if (place != found_.places.end()) {
            return HeldWaypoint{.waypoint = *place, .spot = line->spot, .is_goal = place->id == found_.goal};
        }
    }
    return std::nullopt;
}

void WaypointDesk::update(const Scene& scene, float seconds) {
    take_pictures();
    seconds_to_places_ -= seconds;
    if (seconds_to_places_ <= 0.0F) {
        seconds_to_places_ = kPlacesEvery;
        find_places(scene);
    }
    seconds_to_choice_ -= seconds;
    if (seconds_to_choice_ <= 0.0F) {
        seconds_to_choice_ = kChoiceEvery;
        choose_signs(scene);
    }
    constexpr float kFaint = 0.25F;
    brightness_ = std::clamp(brightness_ + (scene.has_options ? -seconds : seconds) / kFadeSeconds, kFaint, 1.0F);
    shown_.clear();
    lines_.clear();
    std::erase_if(signs_, [&](auto& sign) { return !follow(sign.second, scene, seconds); });
    std::ranges::sort(shown_, std::ranges::greater{},
                      [](const ShownWaypoint& sign) { return std::pair{!sign.at_edge, sign.stand.metres}; });
}

void WaypointDesk::find_places(const Scene& scene) {
    const auto eyes = scene.eyes();
    found_ = finder_.find(scene.world.at({eyes.x, 0.0F, eyes.z}));
}

void WaypointDesk::choose_signs(const Scene& scene) {
    std::vector<WaypointSight> sights;
    std::vector<simd_float3> ways;
    const auto& places = found_.places;
    for (const auto& place : places) {
        const auto way = ways.emplace_back(way_to(place.place, scene));
        sights.push_back(WaypointSight::of(place, vec(way), std::hypot(way.x, way.z)));
    }
    for (auto& [id, sign] : signs_) {
        sign.is_wanted = false;
    }
    for (const auto& chosen : choice_.choose(sights, found_.goal)) {
        auto& sign = signs_[places[chosen.sight].id];
        sign.is_wanted = true;
        sign.wanted_level = static_cast<float>(chosen.level);
        sign.is_behind_land = is_behind_land(ways[chosen.sight], scene);
        sign.places = {{places[chosen.sight], sights[chosen.sight].metres}};
        for (const auto other : chosen.others) {
            sign.places.push_back({places[other], sights[other].metres});
        }
    }
}

void WaypointDesk::take_pictures() {
    while (const auto painted = link_.pictures.take()) {
        for (auto& [id, sign] : signs_) {
            if (sign.words == painted->words) {
                sign.picture = painted->picture;
            }
        }
    }
}

bool WaypointDesk::follow(Sign& sign, const Scene& scene, float seconds) {
    const auto change = seconds / kFadeSeconds;
    const bool is_ready = sign.is_wanted && sign.picture != nullptr;
    sign.opacity = std::clamp(sign.opacity + (is_ready ? change : -change), 0.0F, 1.0F);
    if (!sign.is_wanted && sign.opacity <= 0.0F) {
        return false;
    }
    const auto rise = sign.wanted_level - sign.level;
    sign.level = sign.opacity > 0.0F ? sign.level + std::clamp(rise, -change, change) : sign.wanted_level;
    const auto& first = sign.places.front().waypoint;
    const auto way = way_to(first.place, scene);
    ShownWaypoint shown{.picture = sign.picture,
                        .stand = WaypointStand::of(vec(way), sign.level),
                        .at_edge = std::nullopt,
                        .opacity = sign.opacity * brightness_,
                        .is_goal = first.id == found_.goal,
                        .is_behind_land = sign.is_behind_land};
    const auto sight = WaypointSight::of(first, vec(way), 0.0F);
    const auto aside = std::remainder(sight.yaw - scene.room.yaw() - scene.head.yaw,
                                      2.0F * std::numbers::pi_v<float>);
    const auto sign_pitch = sight.sign_pitch(sign.level);
    const auto above = sign_pitch - scene.head.pitch;
    if (shown.is_goal) {
        shown.at_edge = arrow_.update(aside, above);
    }
    // Apps do not learn where the eyes look, so the middle of the view has to do.
    const auto wider = sign.is_open ? 1.4F : 1.0F;
    sign.is_open = !shown.at_edge && std::abs(aside) < 7 * kDegree * wider &&
                   std::abs(above) < 6 * kDegree * wider;
    ask_for_picture(sign, shown, seconds);
    if (sign.picture != nullptr && sign.opacity > 0.0F) {
        add_lines(sign, {.eyes = {scene.head.x, scene.head.y, scene.head.z},
                         .yaw = shown.at_edge ? scene.head.yaw + shown.at_edge->yaw : sight.yaw - scene.room.yaw(),
                         .pitch = shown.at_edge ? scene.head.pitch + shown.at_edge->pitch : sign_pitch},
                  shown.is_goal);
        shown_.push_back(std::move(shown));
    }
    return true;
}

void WaypointDesk::add_lines(const Sign& sign, WaypointPress::Sign seen, bool is_goal) {
    const auto line_pixels = ShownWaypoint::kLinePoints * ShownWaypoint::kPixelsPerPoint;
    seen.half_line *= is_goal ? WaypointStand::kGoal : 1.0F;
    seen.half_width = seen.half_line * static_cast<float>(sign.picture->width) / line_pixels;
    const auto count = std::min(sign.words.places.size(), sign.places.size());
    for (std::size_t i = 0; i < count; ++i) {
        lines_.push_back({sign.places[i].waypoint.id, seen.line(count - 1 - i)});
    }
}

void WaypointDesk::ask_for_picture(Sign& sign, const ShownWaypoint& shown, float seconds) {
    /// After this long the picture was lost.
    constexpr float kPatienceSeconds = 2.0F;
    const auto count = sign.is_open ? std::min(sign.places.size(), WaypointWords::kMostPlaces) : 1;
    // At the edge it leads to the goal alone.
    const auto others = shown.at_edge ? 0 : sign.places.size() - count;
    WaypointWords words{.places = {}, .others = others, .arrow = arrow_for(shown.at_edge)};
    for (std::size_t i = 0; i < count; ++i) {
        words.places.push_back(WaypointWords::place(sign.places[i].waypoint, sign.places[i].metres));
    }
    sign.seconds_since_asked += seconds;
    const bool is_lost = sign.picture == nullptr && sign.seconds_since_asked > kPatienceSeconds;
    if (words != sign.words || is_lost) {
        sign.words = std::move(words);
        sign.seconds_since_asked = 0.0F;
        link_.on_sign(sign.words);
    }
}

}  // namespace vw::client
