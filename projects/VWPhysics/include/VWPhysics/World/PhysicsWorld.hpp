#pragma once

#include <VWPhysics/Backends/ProcessorBackEnd.hpp>
#include <VWPhysics/Registry/PartList.hpp>
#include <VWPhysics/Stages/Crew.hpp>
#include <VWPhysics/World/WorldState.hpp>

#include <concepts>
#include <optional>
#include <utility>
#include <variant>

namespace vw::physics {

/// Everything that has weight. The game registers what it brings along:
///
///   PhysicsWorld world{catalogue, settings, Crew{ProcessorBackEnd{threads}},
///                      BallGravity{}, LandGround{land}, TouchRules{rights}, HitNews{}};
///
/// The same parts, catalogue and settings on a server and a headset give the same steps.
/// Whatever the world remembers is in its WorldState; back ends keep nothing.
template <typename Team, Part... Parts>
class PhysicsWorld {
public:
    PhysicsWorld(Catalogue catalogue, const Settings& settings, Team crew, Parts... parts)
        : state_(std::move(catalogue), settings),
          crew_(std::move(crew)),
          parts_(std::move(parts)...) {}

    /// Puts another part in the world's place, as when the land is given after the world is
    /// made. `T` must be one the world already knows, so the new part takes its number.
    template <Part T>
        requires((std::same_as<T, Parts>) || ...)
    void set_part(T part) {
        parts_.template set<T>(std::move(part));
    }

    /// The hull around some points, for a Thing::made from then on, as when somebody builds
    /// while the world runs. It stays for good.
    [[nodiscard]] Refusal add(ShapeId id, std::span<const Real3> points) {
        return state_.add(id, points);
    }
    [[nodiscard]] Refusal put(const Thing& thing) { return state_.put(thing); }
    void remove(BodyId body) { state_.remove(body); }
    [[nodiscard]] std::optional<BodyView> look_at(BodyId body) const { return state_.look_at(body); }

    /// Newton seconds at the middle of its mass, from the next step on. Wakes it.
    void push(BodyId body, const Real3& impulse) { state_.push(body, impulse); }
    /// Newton-metre seconds around the middle of its mass, from the next step on. Wakes it.
    void twist(BodyId body, const Real3& angular_impulse) { state_.twist(body, angular_impulse); }
    /// For things that are led: where they are after the next step.
    void lead(BodyId body, const globe::Place& place, const Turn& turn) {
        state_.lead(body, place, turn);
    }
    /// For things in somebody's hand, before each step as long as they hold it.
    void pull(BodyId body, const Pull& pull) { state_.pull(body, pull); }
    /// Puts a thing exactly so, as when the server knows better.
    void correct(BodyId body, const globe::Place& place, const Turn& turn, const Real3& speed,
                 const Real3& spin) {
        state_.correct(body, place, turn, speed, spin);
    }

    /// For land that was reshaped or has arrived.
    void ground_changed(const globe::PieceId& piece) { state_.forget_ground(piece); }
    /// For things whose rules changed.
    void ask_again(BodyId body) { state_.forget_pairs_of(body); }

    /// Moves everything on by one step. Parts have their turn in the order of their numbers:
    /// filters and the ground when things come near, gravity and forces before the step,
    /// listeners after it.
    void step() {
        state_.begin();
        // What is woken by a touch takes part in the same step, so there may be more rounds.
        while (state_.next_round()) {
            crew_.run(state_.forces_job(parts_), plan_);
            state_.add_pulls();
            state_.find_neighbours(crew_, plan_);
            ask_filters();
            lay_ground();
            state_.find_touches(crew_, plan_);
        }
        state_.solve(crew_, plan_);
        tell();
    }

    /// Writes down everything that a step depends on, so that go_back() leads to the same
    /// steps again: for a headset that was ahead and is corrected. `memory` can be used
    /// many times and then needs no new room.
    void save(WorldMemory& memory) const { memory = state_.memory(); }
    void go_back(const WorldMemory& memory) { state_.go_back(memory); }

    [[nodiscard]] Team& crew() { return crew_; }
    [[nodiscard]] StagePlan& plan() { return plan_; }
    [[nodiscard]] const WorldState& state() const { return state_; }
    [[nodiscard]] WorldState& state() { return state_; }
    template <Part T>
    [[nodiscard]] T& part() { return parts_.template get<T>(); }

private:
    void ask_filters() {
        state_.judge_new_pairs([this](const BodyCard& a, const BodyCard& b) {
            bool may = true;
            parts_.each([&]<typename T>(T& part) {
                if constexpr (FilterPart<T>) {
                    may = may && part.may_touch(a, b);
                }
            });
            return may;
        });
    }

    void lay_ground() {
        state_.lay_ground([this](const GroundWindow& window, auto heights) {
            bool is_known = false;
            parts_.each([&]<typename T>(T& part) {
                if constexpr (GroundPart<T>) {
                    is_known = is_known || part.heights(window, heights);
                }
            });
            return is_known;
        });
    }

    void tell() {
        for (const auto& any : state_.events()) {
            std::visit([this](const auto& event) {
                parts_.each([&]<typename T>(T& part) {
                    if constexpr (ListenerPart<T>) {
                        part.hear(event);
                    }
                });
            }, any);
        }
        state_.forget_events();
    }

    WorldState state_;
    StagePlan plan_;
    Team crew_;
    PartList<Parts...> parts_;
};

}  // namespace vw::physics
