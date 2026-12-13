#pragma once

#include <VWClientCore/Loose/FlyingThing.hpp>
#include <VWClientCore/Loose/HeldThing.hpp>
#include <VWClientCore/Loose/LooseView.hpp>
#include <VWLoose/News/LooseWire.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>

#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace vw::client {

/// What this player holds and has just thrown. The device works it out by itself with the same
/// physics as the server, so that nothing waits for the connection, and is corrected when the
/// server knows better. `Ground` is the part that knows the land.
template <physics::GroundPart Ground>
class OwnThings {
public:
    using Hand = loose::Hand;
    using Hands = std::array<HandPlace, 2>;

    /// What the server has to be told after a tick.
    struct Word {
        std::vector<packets::VWLooseGripPacket> grips;
        std::optional<packets::VWLooseHandsPacket> hands;
    };

    OwnThings(PlayerId who, Ground ground) : who_(who), world_(std::move(ground)) {}

    /// False when the thing is unknown, somebody has it, or the hand is full.
    bool take(Hand hand, physics::BodyId thing, const HandPlace& at, const LooseView& view) {
        auto& held = held_[index(hand)];
        const auto word = view.last_word(thing);
        if (held || !word || view.holder_of(thing) || !world_.take(who_, hand, thing)) {
            return false;
        }
        flying_.erase(thing);
        held = Held{.thing = thing, .with = HeldThing{at, word->place, word->turn}};
        grips_.emplace_back(wish(hand, at), true);
        return true;
    }
    void let_go(Hand hand, const HandPlace& at) {
        auto& held = held_[index(hand)];
        if (!held) {
            return;
        }
        const auto last = wish(hand, at);
        grips_.emplace_back(last, false);
        world_.let_go_after(who_, hand, loose::LooseWire::read(last));
        const auto speed = held->with.wanted_speed(at);
        flying_.insert_or_assign(
            held->thing, FlyingThing{{.at = 0.0,
                                      .place = held->with.shown_place(at, share_),
                                      .turn = held->with.shown_turn(at, share_),
                                      .speed = speed,
                                      .spin = at.spin}});
        held.reset();
    }
    [[nodiscard]] std::optional<physics::BodyId> thing_in(Hand hand) const {
        const auto& held = held_[index(hand)];
        return held ? std::optional{held->thing} : std::nullopt;
    }

    /// For a tick of the world, 30 times a second.
    [[nodiscard]] Word tick(const globe::Place& feet, const Hands& hands, LooseView& view) {
        learn(view);
        world_.stand(who_, feet);
        Word word{.grips = std::exchange(grips_, {}), .hands = std::nullopt};
        std::vector<wire::LooseHand> wishes;
        for (const auto hand : {Hand::Left, Hand::Right}) {
            if (held_[index(hand)]) {
                wishes.push_back(wish(hand, hands[index(hand)]));
                world_.wish(who_, hand, loose::LooseWire::read(wishes.back()));
            }
        }
        if (!wishes.empty()) {
            word.hands.emplace(std::move(wishes));
        }
        world_.tick();
        look_at_held(hands, view);
        look_at_flying(view);
        share_ = 0.0F;
        return word;
    }

    /// Moves on by one frame. `share` of the time to the next tick is over.
    void advance(float seconds, float share) {
        share_ = share;
        for (auto& [thing, flying] : flying_) {
            flying.advance(seconds, share);
        }
    }
    /// Where something of one's own is drawn in this frame. Empty for all other things.
    [[nodiscard]] std::optional<physics::Stand> shown(physics::BodyId thing, const Hands& hands) const {
        for (std::size_t i = 0; i < held_.size(); ++i) {
            if (held_[i] && held_[i]->thing == thing) {
                return physics::Stand{held_[i]->with.shown_place(hands[i], share_),
                                      held_[i]->with.shown_turn(hands[i], share_)};
            }
        }
        const auto flying = flying_.find(thing);
        if (flying == flying_.end()) {
            return std::nullopt;
        }
        return physics::Stand{flying->second.shown().place, flying->second.shown().turn};
    }

private:
    /// The answer to taking a thing is there by then, or never comes.
    static constexpr int kPatienceTicks = 45;

    struct Held {
        physics::BodyId thing{};
        HeldThing with;
        int ticks = 0;
        bool is_agreed = false;
    };

    [[nodiscard]] static std::size_t index(Hand hand) { return hand == Hand::Left ? 0 : 1; }

    [[nodiscard]] wire::LooseHand wish(Hand hand, const HandPlace& at) {
        const auto& held = *held_[index(hand)];
        physics::Pull pull;
        pull.place = held.with.wanted_place(at);
        pull.turn = held.with.wanted_turn(at);
        pull.speed = held.with.wanted_speed(at);
        pull.spin = at.spin;
        return loose::LooseWire::write(
            loose::Hold{.who = who_, .hand = hand, .thing = held.thing, .wish = pull}, ++count_);
    }

    /// Everything else is where the server says.
    void learn(const LooseView& view) {
        std::map<physics::BodyId, double> still_known;
        for (const auto& shown : view.things()) {
            const auto word = *view.last_word(shown.thing);
            const auto known = known_.find(shown.thing);
            const bool is_new = known == known_.end();
            if (is_new) {
                static_cast<void>(world_.put({.card = {shown.thing, shown.kind},
                                              .place = word.place,
                                              .turn = word.turn,
                                              .speed = word.speed,
                                              .spin = word.spin}));
            } else if (known->second != word.at && !flying_.contains(shown.thing) &&
                       thing_in(Hand::Left) != shown.thing && thing_in(Hand::Right) != shown.thing) {
                world_.correct(view_of(shown.thing, shown.kind, word));
            }
            still_known[shown.thing] = word.at;
        }
        for (const auto& [thing, at] : known_) {
            if (!still_known.contains(thing)) {
                world_.remove(thing);
                flying_.erase(thing);
            }
        }
        known_ = std::move(still_known);
    }

    void look_at_held(const Hands& hands, LooseView& view) {
        for (const auto hand : {Hand::Left, Hand::Right}) {
            auto& held = held_[index(hand)];
            if (!held) {
                continue;
            }
            const auto& at = hands[index(hand)];
            const auto holder = view.holder_of(held->thing);
            held->is_agreed = held->is_agreed || holder == who_;
            const bool is_refused = held->is_agreed ? holder != who_
                                                    : holder || ++held->ticks > kPatienceTicks;
            const auto now = world_.look_at(held->thing);
            if (is_refused || !now || world_.hold_of(held->thing) == nullptr) {
                world_.let_go(who_, hand);
                view.take_over(held->thing, {.at = 0.0,
                                             .place = held->with.shown_place(at, 1.0F),
                                             .turn = held->with.shown_turn(at, 1.0F)});
                held.reset();
                continue;
            }
            held->with.hangs_behind(physics::Real3::from(now->place - held->with.wanted_place(at)),
                                    now->turn * held->with.wanted_turn(at).back());
        }
    }

    void look_at_flying(LooseView& view) {
        std::erase_if(flying_, [&](auto& one) {
            auto& [thing, flying] = one;
            if (const auto now = world_.look_at(thing)) {
                flying.went_on(*now);
            }
            const auto word = view.last_word(thing);
            const auto since = view.free_since(thing);
            if (word && since) {
                const auto steps = static_cast<int>(
                    std::lround((word->at - *since) / loose::LooseWorld<Ground>::kTickSeconds));
                if (const auto wrong = flying.compare(*word, steps)) {
                    put_right(thing, *wrong);
                }
                if (word->at >= *since && word->is_at_rest && flying.is_at_rest()) {
                    view.take_over(thing, flying.shown());
                    return true;
                }
            }
            const bool is_over = !word || flying.steps() > FlyingThing::kMostSteps ||
                                 (since && view.holder_of(thing));
            if (is_over && word) {
                view.take_over(thing, flying.shown());
            }
            return is_over;
        });
    }

    void put_right(physics::BodyId thing, const FlyingThing::Correction& wrong) {
        if (auto now = world_.look_at(thing)) {
            now->place = physics::moved_on(now->place, wrong.metres);
            now->speed += wrong.metres_per_second;
            world_.correct(*now);
        }
    }

    [[nodiscard]] static physics::BodyView view_of(physics::BodyId thing, physics::KindId kind,
                                                   const ThingPath::Moment& moment) {
        physics::BodyView view;
        view.card = {thing, kind};
        view.place = moment.place;
        view.turn = moment.turn;
        view.speed = moment.speed;
        view.spin = moment.spin;
        return view;
    }

    PlayerId who_;
    loose::LooseWorld<Ground> world_;
    std::array<std::optional<Held>, 2> held_;
    std::map<physics::BodyId, FlyingThing> flying_;
    /// What is in the world, and the moment of the server's last word about it.
    std::map<physics::BodyId, double> known_;
    std::vector<packets::VWLooseGripPacket> grips_;
    std::uint32_t count_ = 0;
    float share_ = 0.0F;
};

}  // namespace vw::client
