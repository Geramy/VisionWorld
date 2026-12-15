#include <VWClientCore/Things/ThingDesk.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using avatar::Vector3;

/// Where a point of the player's room is in the frame of a city.
Vector3 in_city(const ThingDesk::Scene& scene, const land::CityPlace& city, float x, float y,
                float z) {
    const auto there = scene.room.to_world({.x = x, .z = z});
    return things::CityFrame{city}.local(
        scene.scene.at({there.x, y + scene.room.height(), there.z}));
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

void ThingDesk::place(const wire::WorldPosition& spot, const land::CityPlace& city, const things::ThingForm& form,
                      float yaw) {
    things::Thing thing{.form = form, .owner = player_};
    thing.pose.turn = things::ThingTurn::about_up(yaw);
    auto middle = things::CityFrame{city}.local(spot);
    middle.y += thing.form.size.metres().y / 2.0F;
    thing.pose.place = things::ThingPlace::at(middle);
    // So it does not reach over the edge of the city.
    thing = ThingGrip{GripWay::Move, thing, {}}.moved({});
    ask({.after = ThingRest{moment_, ground_}.settled({city, thing}), .city = city});
}

void ThingDesk::remove(ThingId id) {
    if (const auto thing = find(id)) {
        ask({.before = thing->thing, .city = thing->city});
    }
}

void ThingDesk::take_back() {
    let_go();
    ++steps_back_;
}

void ThingDesk::take(ThingId id, GripWay way) {
    if (const auto thing = find(id)) {
        held_ = Held{.thing = *thing, .way = way};
        tell_(advice_for(way));
    }
}

void ThingDesk::update(PinchClaims& claims, const Scene& scene, float seconds) {
    hear();
    ground_ = scene.ground;
    changes_.update(squares_, seconds);
    if (held_) {
        hold(claims, scene, seconds);
    }
    moment_ = changes_.over(squares_, held_ && held_->pinched
                                          ? std::optional{CityThing{held_->thing.city,
                                                                    held_->pinched->thing}}
                                          : std::nullopt);
    moment_.player = player_;
    moment_.owners = owners_;
    if (steps_back_ > 0 && !changes_.has_unanswered()) {
        --steps_back_;
        undo_newest();
    }
}

void ThingDesk::undo_newest() {
    const auto* change = history_.newest();
    if (change == nullptr) {
        tell_("There is nothing to take back.");
        return;
    }
    if (change->after) {
        const auto now = find(change->thing());
        if (!now || now->thing.form != change->after->form ||
            now->thing.pose != change->after->pose || now->thing.hold != change->after->hold ||
            now->thing.interactable != change->after->interactable ||
            now->thing.collision != change->after->collision) {
            history_.forget_newest();
            tell_("Someone has changed it since. It stays as it is.");
            return;
        }
    } else if (change->before->owner != player_) {
        history_.forget_newest();
        tell_("It went back to its owner.");
        return;
    }
    if (const auto number = ask(BuildHistory::opposite(*change))) {
        history_.undo_newest(*number);
    }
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

std::optional<std::uint32_t> ThingDesk::ask(const OwnChanges::Change& change) {
    const auto number = link_.ask(change.request());
    if (number) {
        changes_.add(*number, change);
    } else {
        tell_(std::string{in_words(land::Refusal::Busy)});
    }
    return number;
}

void ThingDesk::hear() {
    if (const auto* around = link_.take_around()) {
        squares_ = around->squares;
        owners_ = around->owners;
        player_ = around->player;
    }
    while (const auto answer = link_.take_answer()) {
        const auto change = changes_.hear(answer->number, !answer->refusal, answer->made);
        if (change && answer->refusal) {
            tell_(std::string{in_words(*answer->refusal)});
        } else if (change) {
            history_.hear(answer->number, *change);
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
        .thing = thing->thing,
        .lay = ThingRest{moment_, ground_}.holds(*thing)});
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
        pinched.thing = held_->way == GripWay::Move ? carried(hand) : pinched.grip.moved(hand);
    }
}

things::Thing ThingDesk::carried(const Vector3& hand) const {
    const auto& pinched = *held_->pinched;
    const auto& city = held_->thing.city;
    const ThingRest rest{moment_, ground_};
    const auto beside = pinched.grip.moved({hand.x, 0.0F, hand.z});
    auto thing = pinched.lay ? rest.settled({city, beside}) : beside;
    const auto lift = std::max(std::abs(hand.y) - kLiftMetres, 0.0F);
    if (lift == 0.0F) {
        return thing;
    }
    const auto above = pinched.grip.moved({hand.x, std::copysign(lift, hand.y), hand.z});
    thing.pose.place.y += above.pose.place.y - beside.pose.place.y;
    // Nothing is pushed into the ground or into what is below it.
    const auto settled = rest.settled({city, thing});
    const bool is_too_low = settled.pose.place.y > thing.pose.place.y;
    return is_too_low || rest.holds({city, thing}) ? settled : thing;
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
