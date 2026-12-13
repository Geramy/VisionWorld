#pragma once

#include <VWPhysics/Backends/SpareThreads.hpp>
#include <VWPhysics/Backends/WorkerPool.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>

#include <algorithm>
#include <cstddef>
#include <memory>

namespace vw::physics {

/// Does every stage with the plain C++ that each job brings along in work(), which is what
/// all other back ends are compared with.
class ProcessorBackEnd : public IBackEnd<ProcessorBackEnd> {
public:
    static constexpr BackEndId kId = BackEndId::Processor;
    static constexpr bool gives_same_bytes(StageId) { return true; }

    /// With 1 everything happens on the thread that calls.
    explicit ProcessorBackEnd(unsigned threads = 1)
        : threads_(threads), pool_(threads > 1 ? std::make_unique<WorkerPool>(threads - 1) : nullptr) {}

    /// They work as long as this back end exists, also after it has been moved.
    [[nodiscard]] SpareThreads spare_threads() const { return SpareThreads{pool_.get()}; }

private:
    friend class IBackEnd<ProcessorBackEnd>;

    /// Fewer units than this are not worth waking a thread for.
    static constexpr std::size_t kFewest = 32;

    template <typename Job>
        requires requires(const Job& job, const Share& share) { job.work(share); }
    void do_start(const Job& job, const Share& share) {
        is_shared_ = pool_ != nullptr && share.size() > kFewest;
        if (is_shared_) {
            // Pieces of different weight even out when there are some more than threads.
            constexpr std::size_t kPiecesEach = 4;
            const auto piece = std::max<std::size_t>(share.size() / (threads_ * kPiecesEach), 8);
            pool_->start([](const void* any, const Share& some) {
                static_cast<const Job*>(any)->work(some);
            }, &job, share, piece);
        }
    }

    template <typename Job>
        requires requires(const Job& job, const Share& share) { job.work(share); }
    [[nodiscard]] bool do_finish(const Job& job, const Share& share) {
        if (is_shared_) {
            pool_->finish();
        } else if (share.size() > 0) {
            job.work(share);
        }
        return true;
    }

    /// There are as many pieces as threads, and each is one seat. The job gets done with any
    /// number of them, so a thread that is busy elsewhere is only missed.
    template <TeamJob Job>
    void do_start(const Job& job, const Share& share) {
        is_shared_ = pool_ != nullptr && share.size() > 0;
        if (is_shared_) {
            board_->clear();
            team_ = {&job, board_.get(), pool_->count()};
            pool_->start([](const void* any, const Share&) {
                const auto& team = *static_cast<const Team*>(any);
                static_cast<const Job*>(team.job)->work(Seat{*team.board, team.count});
            }, &team_, {0, pool_->count()}, 1);
        }
    }

    template <TeamJob Job>
    [[nodiscard]] bool do_finish(const Job& job, const Share& share) {
        if (is_shared_) {
            pool_->finish();
        } else if (share.size() > 0) {
            job.work(Seat{});
        }
        return true;
    }

    struct Team {
        const void* job = nullptr;
        StepBoard* board = nullptr;
        std::size_t count = 1;
    };

    std::size_t threads_;
    std::unique_ptr<WorkerPool> pool_;
    std::unique_ptr<StepBoard> board_ = std::make_unique<StepBoard>();
    Team team_;
    bool is_shared_ = false;
};

}  // namespace vw::physics
