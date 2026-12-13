#pragma once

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

    std::size_t threads_;
    std::unique_ptr<WorkerPool> pool_;
    bool is_shared_ = false;
};

}  // namespace vw::physics
