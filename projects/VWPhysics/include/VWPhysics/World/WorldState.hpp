#pragma once

#include <VWPhysics/Backends/Harvest.hpp>
#include <VWPhysics/Broadphase/BoundsJob.hpp>
#include <VWPhysics/Broadphase/NeighboursJob.hpp>
#include <VWPhysics/Contacts/PairContactsJob.hpp>
#include <VWPhysics/Ground/GroundContactsJob.hpp>
#include <VWPhysics/Ground/GroundShelf.hpp>
#include <VWPhysics/Pulling/Pull.hpp>
#include <VWPhysics/Registry/Catalogue.hpp>
#include <VWPhysics/Registry/ForcesJob.hpp>
#include <VWPhysics/Solver/GroupJob.hpp>
#include <VWPhysics/Solver/GroupSolver.hpp>
#include <VWPhysics/Solver/Grouper.hpp>
#include <VWPhysics/Solver/MovementJob.hpp>
#include <VWPhysics/Solver/SolverJob.hpp>
#include <VWPhysics/Stages/StagePlan.hpp>
#include <VWPhysics/World/EventDesk.hpp>
#include <VWPhysics/World/Thing.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::physics {

/// Everything that a PhysicsWorld knows about its things, and the work between the stages.
class WorldState {
public:
    WorldState(Catalogue catalogue, const Settings& settings);

    /// The hull around some points, for a Thing::made from then on. It stays for good.
    [[nodiscard]] Refusal add(ShapeId id, std::span<const Real3> points) {
        return catalogue_.add(id, points);
    }
    [[nodiscard]] Refusal add_mesh(ShapeId id, std::span<const Real3> points,
                                   std::span<const std::uint32_t> indices) {
        return catalogue_.add_mesh(id, points, indices);
    }
    [[nodiscard]] const Hull* find_hull(ShapeId id) const { return catalogue_.find_hull(id); }
    [[nodiscard]] const MeshHeader* find_mesh(ShapeId id) const { return catalogue_.find_mesh(id); }
    /// What the world takes `kind` for, if it takes it.
    [[nodiscard]] Shape shape_of(const BodyKind& kind) const { return catalogue_.shape_of(kind); }
    [[nodiscard]] Refusal put(const Thing& thing);
    void remove(BodyId body);
    [[nodiscard]] std::optional<BodyView> look_at(BodyId body) const;
    void push(BodyId body, const Real3& impulse);
    void twist(BodyId body, const Real3& angular_impulse);
    void lead(BodyId body, const globe::Place& place, const Turn& turn);
    void pull(BodyId body, const Pull& pull);
    void correct(BodyId body, const globe::Place& place, const Turn& turn, const Real3& speed,
                 const Real3& spin);
    void forget_ground(const globe::PieceId& piece);
    void forget_pairs_of(BodyId body);

    /// Calls `look(body, stand)` for everything whose box in the tree meets `bounds`, in no
    /// special order.
    template <typename Look>
    void each_near(const Bounds& bounds, Look&& look) const {
        memory_.tree.each_meeting(bounds, [&](std::uint32_t slot) {
            look(memory_.table.bodies[slot], memory_.table.stands[slot]);
        });
    }
    [[nodiscard]] Hulls hulls() const { return catalogue_.hulls(); }
    [[nodiscard]] Meshes meshes() const { return catalogue_.meshes(); }

    [[nodiscard]] const WorldMemory& memory() const { return memory_; }
    void go_back(const WorldMemory& memory);
    [[nodiscard]] std::span<const Event> events() const { return desk_.events(); }
    void forget_events() { desk_.clear(); }

    /// The pieces of a step, in this order.
    void begin();
    /// False when nothing is left that the round before has woken.
    [[nodiscard]] bool next_round();
    template <Part... Parts>
    [[nodiscard]] ForcesJob<Parts...> forces_job(const PartList<Parts...>& parts) {
        return {parts, round_, memory_.table, memory_.table.gains};
    }
    /// After the forces of the first round, in which all take part that are pulled.
    void add_pulls();
    template <typename Crew>
    void find_neighbours(Crew& crew, StagePlan& plan) {
        boxes_.resize(round_.size());
        crew.run(bounds_job(), plan);
        move_in_tree(crew.spare_threads());
        do {
            crew.run(neighbours_job(), plan);
        } while (has_no_room());
    }
    /// `may_touch(card, card)` is asked once for every new pair.
    template <typename MayTouch>
    void judge_new_pairs(MayTouch&& may_touch) {
        memory_.pairs.add(candidates_, [&](Pair& pair) {
            const auto& bodies = memory_.table.bodies;
            pair.may_touch = may_touch(bodies[pair.a].card, bodies[pair.b].card);
            pair.manifold = memory_.manifolds.take();
            return true;
        });
    }
    /// `load(window, heights)` writes the land of a window, or returns false.
    template <typename Load>
    void lay_ground(Load&& load) {
        for (const auto slot : round_) {
            if (needs_ground(slot)) {
                shelf_.seat_down(slot, memory_.table.stands[slot].place,
                                 memory_.table.bodies[slot].shape.reach, travel_of(slot), load);
                memory_.table.bodies[slot].is_waiting = !shelf_.is_known(slot);
            }
        }
    }
    template <typename Crew>
    void find_touches(Crew& crew, StagePlan& plan) {
        crew.run(pair_contacts_job(), plan);
        crew.run(ground_contacts_job(), plan);
        wake_what_is_hit(crew.spare_threads());
    }
    template <typename Crew>
    void solve(Crew& crew, StagePlan& plan) {
        gather_groups(crew.spare_threads());
        share_out_groups(plan.together_above());
        crew.run(solver_job(), plan);
        for (const auto& group : large_groups_) {
            crew.run(group_job(group), plan);
        }
        stop_at_walls();
        crew.run(movement_job(), plan);
        desk_.look_at_touches(memory_, crew.spare_threads());
        put_to_sleep();
    }

private:
    struct Pulled {
        std::uint32_t slot = 0;
        Pull pull;
    };

    [[nodiscard]] BoundsJob bounds_job();
    [[nodiscard]] NeighboursJob neighbours_job();
    [[nodiscard]] PairContactsJob pair_contacts_job();
    [[nodiscard]] GroundContactsJob ground_contacts_job();
    [[nodiscard]] SolverJob solver_job();
    [[nodiscard]] GroupJob group_job(const Group& group);
    [[nodiscard]] MovementJob movement_job();

    void move_in_tree(const SpareThreads& threads);
    void remove_lost_pairs(const SpareThreads& threads);
    [[nodiscard]] bool has_no_room();
    [[nodiscard]] bool needs_ground(std::uint32_t slot);
    [[nodiscard]] float travel_of(std::uint32_t slot) const;
    void wake_what_is_hit(const SpareThreads& threads);
    [[nodiscard]] bool is_hit(const Pair& pair) const;
    void gather_motions(const SpareThreads& threads);
    void gather_motion(std::uint32_t motion, std::uint32_t slot);
    void gather_groups(const SpareThreads& threads);
    void look_at_pairs(const Share& share, std::vector<Touch>& touches) const;
    void look_at_ground(const Share& share, std::vector<Touch>& touches) const;
    void share_out_groups(std::size_t together_above);
    void stop_at_walls();
    void put_to_sleep();
    void rest_pairs();

    void wake(std::uint32_t slot);
    void wake_around(const Bounds& bounds);
    void look_again_around(const Bounds& bounds);
    void return_pairs();
    void remove_pairs_of(std::uint32_t slot);

    Catalogue catalogue_;
    Settings settings_;
    std::vector<Material> materials_;
    Material ground_;
    WorldMemory memory_;
    GroundShelf shelf_;
    EventDesk desk_;
    /// For the next step.
    std::vector<Pulled> pulls_;

    /// What is written new in each step, kept only for its room.
    std::vector<std::uint32_t> newcomers_;
    std::vector<std::uint32_t> round_;
    std::vector<std::uint32_t> round_free_;
    std::vector<Bounds> boxes_;
    std::vector<std::uint32_t> movers_;
    /// What the search for neighbours writes into, and then what it found.
    std::vector<Pair> room_;
    std::vector<Pair> candidates_;
    std::atomic<std::uint32_t> found_{0};
    std::vector<std::uint32_t> wanted_;
    /// Numbers of pairs that need a closer look by one thread.
    std::vector<std::uint32_t> noted_;
    Harvest<std::uint32_t> notes_;
    std::vector<std::uint32_t> motion_of_;
    std::vector<BodyMotion> motions_;
    std::vector<BodyMass> masses_;
    std::vector<std::uint8_t> is_free_;
    std::vector<std::uint8_t> is_solved_;
    Grouper grouper_;
    std::vector<Group> small_groups_;
    std::vector<Group> large_groups_;
    TouchOrder touch_order_;
    GroupSolver group_solver_;
};

}  // namespace vw::physics
