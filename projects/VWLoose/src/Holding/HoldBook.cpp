#include <VWLoose/Holding/HoldBook.hpp>

#include <algorithm>

namespace vw::loose {

bool HoldBook::take(const Hold& hold) {
    const auto place = std::ranges::lower_bound(holds_, hold.thing, {}, &Hold::thing);
    const bool is_taken = place != holds_.end() && place->thing == hold.thing;
    if (is_taken || find(hold.who, hold.hand) != nullptr) {
        return false;
    }
    holds_.insert(place, hold);
    return true;
}

std::optional<Hold> HoldBook::let_go(PlayerId who, Hand hand) {
    return give_back(find(who, hand));
}

std::optional<Hold> HoldBook::let_go(physics::BodyId thing) { return give_back(find(thing)); }

Hold* HoldBook::find(PlayerId who, Hand hand) {
    const auto found = std::ranges::find_if(holds_, [&](const Hold& hold) {
        return hold.who == who && hold.hand == hand;
    });
    return found == holds_.end() ? nullptr : &*found;
}

const Hold* HoldBook::find(physics::BodyId thing) const {
    const auto place = std::ranges::lower_bound(holds_, thing, {}, &Hold::thing);
    return place != holds_.end() && place->thing == thing ? &*place : nullptr;
}

std::optional<Hold> HoldBook::give_back(const Hold* hold) {
    if (hold == nullptr) {
        return std::nullopt;
    }
    const auto held = *hold;
    holds_.erase(holds_.begin() + (hold - holds_.data()));
    return held;
}

}  // namespace vw::loose
