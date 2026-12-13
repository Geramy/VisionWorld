#pragma once

#include <VWPhysics/Backends/WorkerPool.hpp>
#include <VWPhysics/Stages/Share.hpp>

#include <cstddef>

namespace vw::physics {

/// The processor's threads, lent to another back end for what it has to prepare and to write
/// back. They have nothing else to do during its do_start and do_finish, and only then.
class SpareThreads {
public:
    /// Nobody helps: the calling thread does everything.
    SpareThreads() = default;
    explicit SpareThreads(WorkerPool* pool) : pool_(pool) {}

    [[nodiscard]] std::size_t count() const { return pool_ != nullptr ? pool_->count() : 1; }

    /// Calls `work` with pieces of at most `piece` units until all `units` are done. It
    /// returns after the last one.
    template <typename Work>
    void each(std::size_t units, std::size_t piece, const Work& work) const {
        if (pool_ == nullptr || units <= piece) {
            if (units > 0) {
                work(Share{0, units});
            }
            return;
        }
        pool_->start([](const void* any, const Share& share) {
            (*static_cast<const Work*>(any))(share);
        }, &work, {0, units}, piece);
        pool_->finish();
    }

private:
    WorkerPool* pool_ = nullptr;
};

}  // namespace vw::physics
