#pragma once

#include <VWPhysics/Stages/Share.hpp>

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

namespace vw::physics {

/// Threads that wait for work between the stages. Who calls finish() works along.
class WorkerPool {
public:
    /// `helpers` besides the thread that calls.
    explicit WorkerPool(unsigned helpers);
    ~WorkerPool();
    WorkerPool(const WorkerPool&) = delete;
    WorkerPool& operator=(const WorkerPool&) = delete;

    using Work = void (*)(const void* job, const Share& share);

    /// Sets threads to work on pieces of `share`, each of at most `piece` units. `job` has
    /// to stay until finish().
    void start(Work work, const void* job, const Share& share, std::size_t piece);
    /// Waits for pieces that are being done, not for threads that have not come yet.
    void finish();
    /// How many threads there are, with the one that calls.
    [[nodiscard]] std::size_t count() const { return threads_.size() + 1; }

private:
    void live();
    void take_pieces();

    std::mutex mutex_;
    std::condition_variable wake_;
    std::condition_variable done_;
    std::uint64_t round_ = 0;
    unsigned busy_ = 0;
    bool is_open_ = false;
    bool is_ending_ = false;

    Work work_ = nullptr;
    const void* job_ = nullptr;
    std::size_t last_ = 0;
    std::size_t piece_ = 1;
    std::atomic<std::size_t> next_{0};
    /// The last one, so that all of the above is there before the first thread runs.
    std::vector<std::thread> threads_;
};

}  // namespace vw::physics
