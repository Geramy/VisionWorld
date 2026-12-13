#pragma once

#include <VWPhysics/Contacts/PairContactsJob.hpp>
#include <VWPhysics/Solver/SolverJob.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>

#include <functional>
#include <utility>
#include <vector>

namespace vw::physics::test {

/// Behaves like a graphics chip: it works on copies of its own, and when it is late its work
/// ends only after the processor has done the same share and gone on.
class FakeChip : public IBackEnd<FakeChip> {
public:
    static constexpr BackEndId kId = BackEndId::LoomApple10;
    static constexpr bool gives_same_bytes(StageId stage) {
        return stage == StageId::PairContacts || stage == StageId::Solver;
    }

    /// Every `late_every`-th share is late. 0 for never.
    explicit FakeChip(int late_every = 0) : late_every_(late_every) {}

    [[nodiscard]] int in_time() const { return in_time_; }
    [[nodiscard]] int late() const { return late_; }

private:
    friend class IBackEnd<FakeChip>;

    struct ContactsMemory {
        std::vector<std::uint32_t> wanted;
        std::vector<Pair> pairs;
        std::vector<Body> bodies;
        std::vector<Stand> stands;
        std::vector<Flight> flights;
        std::vector<Material> materials;
        std::vector<Manifold> manifolds;
    };
    struct SolverMemory {
        std::vector<BodyMotion> motions;
        std::vector<BodyMass> masses;
        std::vector<Manifold> manifolds;
        std::vector<Manifold> ground_manifolds;
        std::vector<Touch> touches;
        std::vector<std::uint32_t> members;
        std::vector<Group> groups;
    };

    template <typename T>
    static void copy(std::vector<std::remove_const_t<T>>& to, std::span<T> from) {
        to.assign(from.begin(), from.end());
    }

    void do_start(const PairContactsJob& job, const Share& share) {
        end_late_work();
        auto& own = contacts_;
        copy(own.wanted, job.wanted);
        copy(own.pairs, job.pairs);
        copy(own.bodies, job.bodies);
        copy(own.stands, job.stands);
        copy(own.flights, job.flights);
        copy(own.materials, job.materials);
        copy(own.manifolds, job.manifolds);
        // Hulls stay as they are while the world runs.
        work_ = [this, share, hulls = job.hulls, seconds = job.seconds] {
            auto& my = contacts_;
            PairContactsJob{my.wanted,  my.pairs,     my.bodies, my.stands,
                            my.flights, my.materials, hulls,     my.manifolds, seconds}
                .work(share);
        };
    }

    [[nodiscard]] bool do_finish(const PairContactsJob& job, const Share& share) {
        if (!is_in_time()) {
            return false;
        }
        for (auto i = share.first; i < share.last; ++i) {
            const auto manifold = job.pairs[job.wanted[i]].manifold;
            job.manifolds[manifold] = contacts_.manifolds[manifold];
        }
        return true;
    }

    void do_start(const SolverJob& job, const Share& share) {
        end_late_work();
        auto& own = solver_;
        copy(own.motions, job.motions);
        copy(own.masses, job.masses);
        copy(own.manifolds, job.manifolds);
        copy(own.ground_manifolds, job.ground_manifolds);
        copy(own.touches, job.touches);
        copy(own.members, job.members);
        copy(own.groups, job.groups);
        work_ = [this, share, seconds = job.seconds, parts = job.parts,
                 bounce_speed = job.bounce_speed] {
            auto& my = solver_;
            SolverJob{my.motions, my.masses,  my.manifolds, my.ground_manifolds, my.touches,
                      my.members, my.groups, seconds,      parts,               bounce_speed}
                .work(share);
        };
    }

    [[nodiscard]] bool do_finish(const SolverJob& job, const Share& share) {
        if (!is_in_time()) {
            return false;
        }
        for (auto i = share.first; i < share.last; ++i) {
            const auto& group = job.groups[i];
            for (auto k = group.first_member; k < group.last_member; ++k) {
                job.motions[job.members[k]] = solver_.motions[job.members[k]];
            }
            for (auto k = group.first_touch; k < group.last_touch; ++k) {
                const auto& touch = job.touches[k];
                job.manifold_of(touch) = touch.is_with_ground
                                             ? solver_.ground_manifolds[touch.manifold]
                                             : solver_.manifolds[touch.manifold];
            }
        }
        return true;
    }

    [[nodiscard]] bool is_in_time() {
        ++count_;
        if (late_every_ > 0 && count_ % late_every_ == 0) {
            ++late_;
            return false;
        }
        end_late_work();
        ++in_time_;
        return true;
    }

    /// Writes into the buffers of the chip, whenever that may be.
    void end_late_work() {
        if (work_) {
            std::exchange(work_, nullptr)();
        }
    }

    int late_every_;
    int count_ = 0;
    int in_time_ = 0;
    int late_ = 0;
    std::function<void()> work_;
    ContactsMemory contacts_;
    SolverMemory solver_;
};

}  // namespace vw::physics::test
