#include <VWClientCore/Things/ThingDesk.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <cmath>

namespace vw::client {
namespace {

using avatar::Vector3;

/// Where a point of the player's room is in the frame of a city.
Vector3 in_city(const ThingDesk::Scene& scene, const land::CityPlace& city, float x, float y,
                float z) {
    const auto there = scene.room.to_world({.x = x, .z = z});
    return things::CityFrame{city}.local(
        moved_by(scene.origin, {there.x, y + scene.room.height(), there.z}));
}
Vector3 in_city(const ThingDesk::Scene& scene, const land::CityPlace& city, const Pinch& pinch) {
    return in_city(scene, city, pinch.x, pinch.y, pinch.z);
}

const char* advice_for(GripWay way) {
    switch (way) {
        case GripWay::Move:
            return "Pinch and drag to move it. Tap when it is right.";
        case GripWay::Turn:
            return "Pinch and drag to the side to turn it. Tap when it is right.";
        case GripWay::Size:
            return "Pinch and drag up or down to change its size. Tap when it is right.";
    }
    return "";
}

}  // namespace

void ThingDesk::place(const wire::WorldPosition& spot, things::Shape shape) {
    const auto city = land::CityPlace::containing(spot);
    things::Thing thing{.form = {.shape = shape}, .owner = player_};
    auto middle = things::CityFrame{city}.local(spot);
    middle.y += thing.form.size.metres().y / 2.0F;
    thing.pose.place = things::ThingPlace::at(middle);
    // So it does not reach over the edge of the city.
    ask({.after = ThingGrip{GripWay::Move, thing, {}}.moved({}), .city = city});
}

void ThingDesk::remove(ThingId id) {
    if (const auto thing = find(id)) {
        ask({.before = thing->thing, .city = thing->city});
    }
}

void ThingDesk::take(ThingId id, GripWay way) {
    if (const auto thing = find(id)) {
        held_ = Held{.thing = *thing, .way = way};
        tell_(advice_for(way));
    }
}

void ThingDesk::update(PinchClaims& claims, const Scene& scene, float seconds) {
    hear();
    changes_.update(squares_, seconds);
    if (held_) {
        hold(claims, scene, seconds);
    }
    moment_ = changes_.over(squares_, held_ && held_->pinched
                                          ? std::optional{CityThing{held_->thing.city,
                                                                    held_->pinched->thing}}
                                          : std::nullopt);
    moment_.player = player_;
}

std::optional<CityThing> ThingDesk::find(ThingId id) const {
    std::optional<CityThing> found;
    moment_.for_each([&](const land::CityPlace& city, const things::Thing& thing) {
        if (thing.id == id) {
            found = CityThing{city, thing};
        }
    });
    return found;
}

void ThingDesk::replace(const CityThing& thing, const things::Thing& after) {
    if (after != thing.thing) {
        ask({.before = thing.thing, .after = after, .city = thing.city});
    }
}

void ThingDesk::ask(const OwnChanges::Change& change) {
    if (const auto number = link_.ask(change.request())) {
        changes_.add(*number, change);
    } else {
        tell_(std::string{in_words(land::Refusal::Busy)});
    }
}

void ThingDesk::hear() {
    if (const auto* around = link_.take_around()) {
        squares_ = around->squares;
        player_ = around->player;
    }
    while (const auto answer = link_.take_answer()) {
        const bool is_stored = !answer->refusal;
        if (changes_.hear(answer->number, is_stored, answer->made) && !is_stored) {
            tell_(std::string{in_words(*answer->refusal)});
        }
    }
}

void ThingDesk::hold(PinchClaims& claims, const Scene& scene, float seconds) {
    if (held_->pinched) {
        const auto held = claims.claimed().clicking();
        for (const auto& pinch : {held.walking, held.other}) {
            if (pinch && pinch->number == held_->pinched->pinch.number) {
                drag(*pinch, scene, seconds);
                return;
            }
        }
        release();
        return;
    }
    const auto free = claims.unclaimed().clicking();
    if (const auto& pinch = free.walking ? free.walking : free.other) {
        claims.claim(pinch->number);
        begin(*pinch, scene);
        return;
    }
    held_->idle_seconds += seconds;
    if (held_->idle_seconds > kPatienceSeconds) {
        let_go();
    }
}

void ThingDesk::begin(const Pinch& pinch, const Scene& scene) {
    const auto thing = find(held_->thing.thing.id);
    if (!thing) {
        let_go();
        return;
    }
    held_->thing = *thing;
    const auto eyes = in_city(scene, thing->city, scene.head.x, scene.head.y, scene.head.z);
    held_->pinched.emplace(Held::Pinched{
        .pinch = pinch,
        .grip = {held_->way, thing->thing, thing->thing.pose.place.metres() - eyes},
        .thing = thing->thing});
}

void ThingDesk::drag(const Pinch& pinch, const Scene& scene, float seconds) {
    auto& pinched = *held_->pinched;
    pinched.seconds += seconds;
    const auto& city = held_->thing.city;
    const auto hand = in_city(scene, city, pinch) - in_city(scene, city, pinched.pinch);
    // A hand that only shakes does not move it.
    pinched.has_moved =
        pinched.has_moved || std::hypot(hand.x, hand.y, hand.z) > kStillMetres;
    if (pinched.has_moved) {
        pinched.thing = pinched.grip.moved(hand);
    }
}

void ThingDesk::release() {
    const auto pinched = *held_->pinched;
    held_->pinched.reset();
    held_->idle_seconds = 0.0F;
    if (pinched.has_moved) {
        replace(held_->thing, pinched.thing);
    } else if (pinched.seconds <= kTapSeconds) {
        let_go();
    }
}

}  // namespace vw::client
