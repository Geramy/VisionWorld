#include <VWClientCore/Things/OwnChanges.hpp>

#include <algorithm>

namespace vw::client {

things::ThingRequest OwnChanges::Change::request() const {
    if (!before) {
        return things::PlaceThing{.city = city,
                                  .form = after->form,
                                  .pose = after->pose,
                                  .hold = after->hold,
                                  .interactable = after->interactable,
                                  .collision = after->collision};
    }
    if (!after) {
        return things::RemoveThing{before->id};
    }
    return things::ChangeThing{.thing = before->id,
                               .form = after->form,
                               .pose = after->pose,
                               .hold = after->hold,
                               .interactable = after->interactable,
                               .collision = after->collision};
}

void OwnChanges::add(std::uint32_t number, const Change& change) {
    waiting_.push_back({.number = number, .change = change});
}

std::optional<OwnChanges::Change> OwnChanges::hear(std::uint32_t number, bool is_stored,
                                                  ThingId made) {
    const auto found = std::ranges::find(waiting_, number, &Waiting::number);
    if (found == waiting_.end()) {
        return std::nullopt;
    }
    if (!is_stored) {
        const auto refused = found->change;
        waiting_.erase(found);
        return refused;
    }
    found->is_stored = true;
    found->seconds = 0.0F;
    if (!found->change.before) {
        found->change.after->id = made;
    }
    // The server may never show what it was asked to change again.
    const auto stored = found->change;
    const auto thing = stored.thing();
    waiting_.erase(std::remove_if(waiting_.begin(), found, [&](const Waiting& earlier) {
        return earlier.is_stored && earlier.change.thing() == thing;
    }), found);
    return stored;
}

bool OwnChanges::has_unanswered() const {
    return !std::ranges::all_of(waiting_, &Waiting::is_stored);
}

void OwnChanges::update(const KnownThings::Squares& squares, float seconds) {
    std::erase_if(waiting_, [&](Waiting& one) {
        one.seconds += seconds;
        return one.seconds > (one.is_stored ? kToldSeconds : kLostSeconds) ||
               (one.is_stored && is_shown(one.change, squares));
    });
}

bool OwnChanges::is_shown(const Change& change, const KnownThings::Squares& squares) {
    const auto* shown = KnownThings::find_in(squares, change.thing());
    if (!change.before || !change.after) {
        return (shown != nullptr) == change.after.has_value();
    }
    return shown != nullptr && shown->form == change.after->form &&
           shown->pose == change.after->pose && shown->hold == change.after->hold &&
           shown->interactable == change.after->interactable &&
           shown->collision == change.after->collision;
}

ThingsMoment OwnChanges::over(const KnownThings::Squares& squares,
                              const std::optional<CityThing>& held) const {
    ThingsMoment moment{.squares = squares};
    const auto put = [&](ThingId id, const std::optional<CityThing>& now) {
        if (id != ThingId{}) {
            std::erase_if(moment.own, [&](const CityThing& one) { return one.thing.id == id; });
            moment.hidden.push_back(id);
        }
        if (now) {
            moment.own.push_back(*now);
        }
    };
    for (const auto& [number, change, is_stored, seconds] : waiting_) {
        put(change.thing(), change.after ? std::optional{CityThing{change.city, *change.after}}
                                         : std::nullopt);
    }
    if (held) {
        put(held->thing.id, held);
    }
    std::ranges::sort(moment.hidden);
    return moment;
}

}  // namespace vw::client
