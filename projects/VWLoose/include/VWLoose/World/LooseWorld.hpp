#pragma once

#include <VWLoose/Holding/HoldBook.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWLoose/Things/PlacedShapes.hpp>
#include <VWLoose/World/People.hpp>
#include <VWLoose/World/PlanetGravity.hpp>
#include <VWLoose/World/TouchRules.hpp>
#include <VWPhysics/Backends/ProcessorBackEnd.hpp>
#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/World/PhysicsWorld.hpp>

#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <utility>
#include <vector>

namespace vw::loose {

/// All loose things around some people, and who holds them. The server and each device run
/// the same one, so a device can show the next moments before the server has said anything.
/// `Ground` is the part that knows the land, and `More` are others, as one for the water.
template <physics::GroundPart Ground, physics::Part... More>
class LooseWorld {
public:
    /// A tick of the server is one step.
    static constexpr float kTickSeconds = physics::Settings{}.step_seconds;
    /// From the middle of somebody's body, for a hand that takes or holds a thing.
    static constexpr double kReachMetres = 1.5;

    explicit LooseWorld(Ground ground, unsigned threads = 1, More... more)
        : world_(LooseCatalogue::make(), physics::Settings{},
                 physics::Crew{physics::ProcessorBackEnd{threads}}, PlanetGravity{},
                 std::move(ground), TouchRules{}, std::move(more)...) {}

    [[nodiscard]] physics::Refusal put(const physics::Thing& thing) { return world_.put(thing); }
    /// Adds a placed thing as a dynamic body using its shape, size and material.
    [[nodiscard]] physics::Refusal put_placed(const physics::BodyCard& card,
                                              const things::ThingForm& form,
                                              const globe::Place& place,
                                              const physics::Turn& turn) {
        const auto made = shapes_.dynamic(world_.state(), form);
        return made ? world_.put(made->at(card, place, turn)) : physics::Refusal::TooMany;
    }
    void remove(physics::BodyId thing) {
        give_back(holds_.let_go(thing));
        rules().forget(thing);
        locked_.erase(thing);
        world_.remove(thing);
    }
    /// Controls whether hands may grab `thing`. Defaults to true for standalone loose things.
    void set_interactable(physics::BodyId thing, bool interactable) {
        if (interactable) locked_.erase(thing);
        else { locked_.insert(thing); give_back(holds_.let_go(thing)); }
    }
    [[nodiscard]] bool is_interactable(physics::BodyId thing) const { return !locked_.contains(thing); }
    [[nodiscard]] std::optional<physics::BodyView> look_at(physics::BodyId thing) const {
        return world_.look_at(thing);
    }

    /// Puts a thing exactly so, as when the server knows better.
    void correct(const physics::BodyView& view) {
        world_.correct(view.card.body, view.place, view.turn, view.speed, view.spin);
    }
    /// Newton seconds, as from a kick or a hit.
    void push(physics::BodyId thing, const physics::Real3& impulse) { world_.push(thing, impulse); }
    /// Newton-metre seconds, as from a torque or rotor control.
    void twist(physics::BodyId thing, const physics::Real3& angular_impulse) { world_.twist(thing, angular_impulse); }
    void excuse_touch(physics::BodyId a, physics::BodyId b) {
        rules().excuse(a, b, TouchRules::kForAsLongAsHeld); world_.ask_again(a);
    }

    /// Before each tick, for everybody whose place is known.
    void stand(PlayerId who, const globe::Place& feet) {
        auto& person = people_.stand(who, feet);
        const bool is_needed = has_things_near(feet);
        if (is_needed && !person.is_in_world) {
            person.before = feet;
            static_cast<void>(world_.put({.card = {person.body, LooseCatalogue::kPerson},
                                          .place = middle_of(feet),
                                          .turn = upright(feet)}));
        } else if (!is_needed && person.is_in_world) {
            world_.remove(person.body);
        } else if (is_needed && person.before == person.feet) {
            world_.correct(person.body, middle_of(feet), upright(feet), {}, {});
        }
        person.is_in_world = is_needed;
    }
    /// What they held falls.
    void leave(PlayerId who) {
        for (const auto hand : {Hand::Left, Hand::Right}) {
            if (const auto hold = holds_.let_go(who, hand)) {
                rules().forget(hold->thing);
            }
        }
        if (const auto* person = people_.find(who); person != nullptr && person->is_in_world) {
            world_.remove(person->body);
        }
        people_.leave(who);
    }

    /// False when it is too far away, the hand is full or somebody else was first.
    [[nodiscard]] bool take(PlayerId who, Hand hand, physics::BodyId thing) {
        const auto* person = people_.find(who);
        const auto view = world_.look_at(thing);
        if (person == nullptr || !view || view->card.kind == LooseCatalogue::kPerson ||
            locked_.contains(thing) ||
            (view->place - middle_of(person->feet)).length() > kReachMetres) {
            return false;
        }
        if (!holds_.take({.who = who,
                          .hand = hand,
                          .thing = thing,
                          .wish = {.place = view->place, .turn = view->turn}})) {
            return false;
        }
        rules().excuse(thing, person->body, TouchRules::kForAsLongAsHeld);
        world_.ask_again(thing);
        return true;
    }
    /// Where a hand wants its thing after the next tick. No hand reaches further than an arm.
    void wish(PlayerId who, Hand hand, const physics::Pull& pull) {
        auto* hold = holds_.find(who, hand);
        const auto* person = people_.find(who);
        if (hold == nullptr || person == nullptr || !pull.is_valid()) {
            return;
        }
        hold->wish = pull;
        hold->quiet_ticks = 0;
        const auto middle = middle_of(person->feet);
        const auto way = pull.place - middle;
        if (const auto length = way.length(); length > kReachMetres) {
            hold->wish.place = physics::moved_on(
                middle, physics::Real3::from(way * (kReachMetres / length)));
        }
    }
    void let_go(PlayerId who, Hand hand) { give_back(holds_.let_go(who, hand)); }
    /// After one more tick with `last`, so that a throw goes as fast as the hand did.
    void let_go_after(PlayerId who, Hand hand, const physics::Pull& last) {
        wish(who, hand, last);
        if (auto* hold = holds_.find(who, hand)) {
            hold->is_opening = true;
        }
    }
    [[nodiscard]] const Hold* hold_of(physics::BodyId thing) const { return holds_.find(thing); }
    /// In the order of the things.
    [[nodiscard]] std::span<const Hold> holds() const { return holds_.all(); }

    void tick() {
        ++tick_;
        for (const auto thing : rules().over(tick_)) {
            world_.ask_again(thing);
        }
        lead_people();
        pull_things();
        world_.step();
        watch_hands();
    }
    /// Nothing moves and nobody is near anything, so a tick costs next to nothing.
    [[nodiscard]] bool is_still() const { return world_.state().memory().awake.empty(); }
    [[nodiscard]] const physics::WorldState& state() const { return world_.state(); }
    /// Puts another land in the physics world's place, as when the store is given after the
    /// world is made.
    void set_ground(Ground ground) { world_.template set_part<Ground>(std::move(ground)); }

private:
    static constexpr std::uint32_t kThrownTicks = 30;

    [[nodiscard]] static globe::Place middle_of(const globe::Place& feet) {
        return physics::moved_on(
            feet, physics::Real3::from(feet.up()) * LooseCatalogue::kPersonMiddle);
    }
    [[nodiscard]] static physics::Turn upright(const globe::Place& feet) {
        return physics::Turn::upright(physics::Real3::from(feet.up()));
    }
    [[nodiscard]] TouchRules& rules() { return world_.template part<TouchRules>(); }

    [[nodiscard]] bool has_things_near(const globe::Place& feet) const {
        constexpr physics::Real3 kNear{2.0F, 2.0F, 2.0F};
        bool is_near = false;
        world_.state().each_near(
            physics::Bounds::around(middle_of(feet), kNear, kNear),
            [&](const physics::Body& body, const physics::Stand&) {
                is_near = is_near || body.card.kind != LooseCatalogue::kPerson;
            });
        return is_near;
    }

    void lead_people() {
        for (const auto& [who, person] : people_.all()) {
            if (person.is_in_world) {
                world_.lead(person.body, middle_of(person.feet), upright(person.feet));
            }
        }
    }
    void pull_things() {
        for (const auto& hold : holds_.all()) {
            // Between two messages the hand goes on as it did.
            const auto later = kTickSeconds * static_cast<float>(hold.quiet_ticks);
            auto pull = hold.wish;
            pull.place = physics::moved_on(pull.place, pull.speed * later);
            pull.turn = pull.turn.turned_by(pull.spin * later);
            world_.pull(hold.thing, pull);
        }
    }
    void watch_hands() {
        std::vector<physics::BodyId> lost;
        for (auto& hold : holds_.all()) {
            const auto view = world_.look_at(hold.thing);
            if (hold.quiet_ticks == 0) {
                const bool is_far =
                    !view || (view->place - hold.wish.place).length() > Hold::kSlipsMetres;
                hold.strained_ticks = is_far ? hold.strained_ticks + 1 : 0;
            }
            if (hold.is_opening || ++hold.quiet_ticks > Hold::kPatienceTicks ||
                hold.strained_ticks > Hold::kSlipsTicks) {
                lost.push_back(hold.thing);
            }
        }
        for (const auto thing : lost) {
            give_back(holds_.let_go(thing));
        }
    }
    void give_back(const std::optional<Hold>& hold) {
        if (!hold) {
            return;
        }
        if (const auto* person = people_.find(hold->who)) {
            rules().excuse(hold->thing, person->body, tick_ + kThrownTicks);
        } else {
            rules().forget(hold->thing);
        }
    }

    using World = decltype(physics::PhysicsWorld{
        std::declval<physics::Catalogue>(), std::declval<physics::Settings>(),
        std::declval<physics::Crew<physics::ProcessorBackEnd>>(), std::declval<PlanetGravity>(),
        std::declval<Ground>(), std::declval<TouchRules>(), std::declval<More>()...});

    World world_;
    PlacedShapes shapes_;
    People people_;
    HoldBook holds_;
    std::set<physics::BodyId> locked_;
    std::uint32_t tick_ = 0;
};

}  // namespace vw::loose
