#include <VWPhysics/Backends/WorkerPool.hpp>

#include <algorithm>

namespace vw::physics {

WorkerPool::WorkerPool(unsigned helpers) {
    threads_.reserve(helpers);
    for (unsigned i = 0; i < helpers; ++i) {
        threads_.emplace_back([this] { live(); });
    }
}

WorkerPool::~WorkerPool() {
    {
        const std::lock_guard lock{mutex_};
        is_ending_ = true;
    }
    wake_.notify_all();
    for (auto& thread : threads_) {
        thread.join();
    }
}

void WorkerPool::start(Work work, const void* job, const Share& share, std::size_t piece) {
    {
        const std::lock_guard lock{mutex_};
        work_ = work;
        job_ = job;
        last_ = share.last;
        piece_ = piece;
        next_.store(share.first, std::memory_order_relaxed);
        is_open_ = true;
        ++round_;
    }
    wake_.notify_all();
}

void WorkerPool::take_pieces() {
    for (;;) {
        const auto first = next_.fetch_add(piece_, std::memory_order_relaxed);
        if (first >= last_) {
            return;
        }
        work_(job_, {first, std::min(first + piece_, last_)});
    }
}

void WorkerPool::finish() {
    take_pieces();
    std::unique_lock lock{mutex_};
    is_open_ = false;
    done_.wait(lock, [this] { return busy_ == 0; });
}

void WorkerPool::live() {
    std::uint64_t seen = 0;
    for (;;) {
        {
            std::unique_lock lock{mutex_};
            wake_.wait(lock, [&] { return is_ending_ || round_ != seen; });
            if (is_ending_) {
                return;
            }
            seen = round_;
            if (!is_open_) {
                continue;
            }
            ++busy_;
        }
        take_pieces();
        const std::lock_guard lock{mutex_};
        if (--busy_ == 0) {
            done_.notify_one();
        }
    }
}

}  // namespace vw::physics
