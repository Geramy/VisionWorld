#pragma once

#include <VWPhysics/Backends/SpareThreads.hpp>
#include <VWPhysics/Backends/Loom/ChipMeshContacts.hpp>
#include <VWPhysics/Backends/Loom/ChipSolver.hpp>
#include <VWPhysics/Contacts/PairContactsJob.hpp>
#include <VWPhysics/Contacts/Surface.hpp>
#include <VWPhysics/Ground/GroundTouch.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace vw::physics {

/// Runs stages on a graphics chip, with kernels written in Loom. They are one source for all
/// chips, see projects/VWPhysics/kernels. It does nothing until a plan lets it help.
template <typename Chip>
class LoomBackEnd : public IBackEnd<LoomBackEnd<Chip>> {
public:
    static constexpr BackEndId kId = Chip::kId;
    static constexpr bool gives_same_bytes(StageId stage) {
        return stage == StageId::Solver || stage == StageId::PairContacts;
    }

    explicit LoomBackEnd(std::unique_ptr<Chip> chip,
                         std::uint32_t largest_group = IslandOrder::kLargestGroup)
        : chip_(std::move(chip)), solver_(largest_group) {
        const bool chip_ok = chip_ != nullptr && chip_->is_ready();
        is_ready_ = chip_ok && solver_.load(*chip_);
        has_mesh_ = chip_ok && mesh_.load(*chip_);
    }

    /// Who helps with packing and unpacking.
    void take_threads(const SpareThreads& threads) { solver_.take_threads(threads); }

    /// False on a machine without the chip, or without its kernels.
    [[nodiscard]] bool is_ready() const { return is_ready_; }
    [[nodiscard]] std::size_t done() const { return done_; }
    [[nodiscard]] std::size_t missed() const { return missed_; }
    /// What the chip itself worked since the last call, by its own clock.
    [[nodiscard]] double take_milliseconds() { return std::exchange(milliseconds_, 0.0); }

private:
    friend class IBackEnd<LoomBackEnd<Chip>>;

    void do_start(const SolverJob& job, const Share& share) {
        is_started_ = is_ready_ && chip_->is_idle() && solver_.start(*chip_, job, share);
    }
    [[nodiscard]] bool do_finish(const SolverJob& job, const Share&) {
        const bool is_done = is_started_ && chip_->finish() && solver_.write(job);
        ++(is_done ? done_ : missed_);
        if (is_done) {
            milliseconds_ += chip_->milliseconds();
        }
        return is_done;
    }

    void do_start(const PairContactsJob& job, const Share& share) {
        mesh_started_ = false;
        mesh_work_.clear();
        mesh_slots_.clear();
        if (!has_mesh_ || job.meshes.empty() || !chip_->is_idle()) {
            return;
        }
        for (auto i = share.first; i < share.last; ++i) {
            const auto& pair = job.pairs[job.wanted[i]];
            if (!pair.may_touch) {
                continue;
            }
            const auto& ba = job.bodies[pair.a];
            const auto& bb = job.bodies[pair.b];
            const bool a_mesh = ba.shape.sort == ShapeSort::Mesh;
            const bool b_mesh = bb.shape.sort == ShapeSort::Mesh;
            if (!a_mesh && !b_mesh) {
                continue;
            }
            const auto& sa = job.stands[pair.a];
            const auto& sb = job.stands[pair.b];
            const Real3 off = Real3::from(sb.place - sa.place);
            const auto travel = (job.flights[pair.b].speed - job.flights[pair.a].speed) * job.seconds;
            const float margin = GroundTouch::kMargin + travel.length();
            const float furthest = ba.shape.reach + bb.shape.reach + margin;
            if (off.dot(off) > furthest * furthest) {
                continue;
            }
            MeshPairWork w{};
            w.offset = off;
            w.margin = margin;
            w.flipped = a_mesh ? 0U : 1U;
            if (a_mesh) {
                w.mesh_shape = ba.shape;
                w.mesh_turn = sa.turn;
                w.other_shape = bb.shape;
                w.other_turn = sb.turn;
            } else {
                w.mesh_shape = bb.shape;
                w.mesh_turn = sb.turn;
                w.other_shape = ba.shape;
                w.other_turn = sa.turn;
            }
            mesh_work_.push_back(w);
            mesh_slots_.push_back(job.wanted[i]);
        }
        if (mesh_work_.size() < 64) {
            return;
        }
        mesh_out_.resize(mesh_work_.size());
        mesh_started_ = mesh_.run_contacts(*chip_, job.meshes, job.hulls, mesh_work_, mesh_out_);
    }
    [[nodiscard]] bool do_finish(const PairContactsJob& job, const Share& share) {
        if (!mesh_started_) {
            return false;
        }
        milliseconds_ += chip_->milliseconds();
        job.work(share);
        for (std::size_t k = 0; k < mesh_slots_.size(); ++k) {
            const auto& pair = job.pairs[mesh_slots_[k]];
            auto& kept = job.manifolds[pair.manifold];
            const auto& gm = mesh_out_[k];
            Manifold now = gm;
            if (now.count > 0) {
                const auto& a = job.bodies[pair.a];
                const auto& b = job.bodies[pair.b];
                const float ra = a.shape.is_round() ? a.shape.radius : 0.0F;
                const float rb = b.shape.is_round() ? b.shape.radius : 0.0F;
                Surface::between(job.materials[static_cast<std::size_t>(a.material)],
                                 job.materials[static_cast<std::size_t>(b.material)])
                    .write_to(now, ra > rb ? ra : rb);
                now.remember(kept);
            }
            kept = now;
        }
        ++done_;
        return true;
    }

    std::unique_ptr<Chip> chip_;
    ChipSolver solver_;
    ChipMeshContacts mesh_;
    std::vector<MeshPairWork> mesh_work_;
    std::vector<std::uint32_t> mesh_slots_;
    std::vector<Manifold> mesh_out_;
    double milliseconds_ = 0.0;
    std::size_t done_ = 0;
    std::size_t missed_ = 0;
    bool is_started_ = false;
    bool is_ready_ = false;
    bool has_mesh_ = false;
    bool mesh_started_ = false;
};

}  // namespace vw::physics
