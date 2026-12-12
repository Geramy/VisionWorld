#pragma once

#include <VWLand/Storage/ILandJournal.hpp>
#include <VWLand/Storage/ILandStore.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace vw::land {

/// Stores changes on a thread of its own, so that a slow store never holds up the
/// world. While the store does not answer, changes wait and are tried again.
template <typename Store>
class ThreadedJournal : public ILandJournal<ThreadedJournal<Store>> {
public:
    static constexpr std::size_t kMaxWaiting = 1'000;

    /// From here on only this thread uses the store.
    ThreadedJournal(Store& store, std::uint16_t server, std::size_t max_waiting = kMaxWaiting)
        : store_(store), server_(server), max_waiting_(max_waiting), thread_([this] { work(); }) {}

    /// What still waits is not stored. Call `drain` first to store it.
    ~ThreadedJournal() {
        {
            const std::scoped_lock lock{mutex_};
            is_stopping_ = true;
        }
        changed_.notify_all();
        thread_.join();
    }

    ThreadedJournal(const ThreadedJournal&) = delete;
    ThreadedJournal& operator=(const ThreadedJournal&) = delete;

    /// Waits until everything is finished. False when that takes too long.
    [[nodiscard]] bool drain(std::chrono::milliseconds timeout) {
        std::unique_lock lock{mutex_};
        return changed_.wait_for(lock, timeout, [&] { return waiting_.empty() || is_broken_; });
    }

    /// False while the store does not answer.
    [[nodiscard]] bool is_reachable() const { return is_reachable_; }

private:
    friend class ILandJournal<ThreadedJournal<Store>>;

    static constexpr std::chrono::milliseconds kFirstPause{50};
    static constexpr std::chrono::milliseconds kLongestPause{2'000};

    [[nodiscard]] bool do_has_room() const {
        const std::scoped_lock lock{mutex_};
        return waiting_.size() < max_waiting_;
    }

    void do_add(LandLedger::Change change) {
        {
            const std::scoped_lock lock{mutex_};
            waiting_.push_back(std::move(change));
        }
        changed_.notify_all();
    }

    [[nodiscard]] std::vector<Finished> do_take_finished() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(finished_, {});
    }

    void do_restart() {
        {
            const std::scoped_lock lock{mutex_};
            waiting_.clear();
            finished_.clear();
            is_broken_ = false;
        }
        changed_.notify_all();
    }

    void work() {
        std::unique_lock lock{mutex_};
        while (true) {
            changed_.wait(lock, [&] { return is_stopping_ || (!is_broken_ && !waiting_.empty()); });
            if (is_stopping_) {
                return;
            }
            const auto change = waiting_.front();
            auto finished = save(*change, lock);
            if (is_stopping_ && finished.result == Saving::Unreachable) {
                return;
            }
            waiting_.pop_front();
            is_broken_ = finished.result != Saving::Saved;
            finished_.push_back(std::move(finished));
            changed_.notify_all();
        }
    }

    /// Tries until the store answers or the thread has to stop. `lock` is let go
    /// while the store works.
    [[nodiscard]] Finished save(const LandChanges& change, std::unique_lock<std::mutex>& lock) {
        auto result = Saving::Unreachable;
        retry(lock, [&] {
            result = store_.save(change);
            return result != Saving::Unreachable;
        });
        Finished finished{result, nullptr};
        if (result == Saving::Overtaken) {
            retry(lock, [&] {
                if (const auto stored = store_.load(server_)) {
                    finished.fresh = std::make_unique<LandLedger>(*stored);
                }
                return finished.fresh != nullptr;
            });
            finished.result = finished.fresh ? Saving::Overtaken : Saving::Unreachable;
        }
        return finished;
    }

    template <typename Attempt>
    void retry(std::unique_lock<std::mutex>& lock, Attempt&& attempt) {
        for (auto pause = kFirstPause; !is_stopping_; pause = std::min(pause * 2, kLongestPause)) {
            lock.unlock();
            is_reachable_ = attempt();
            lock.lock();
            if (is_reachable_) {
                return;
            }
            changed_.wait_for(lock, pause, [&] { return is_stopping_; });
        }
    }

    Store& store_;
    std::uint16_t server_;
    std::size_t max_waiting_;
    mutable std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<LandLedger::Change> waiting_;
    std::vector<Finished> finished_;
    bool is_stopping_ = false;
    bool is_broken_ = false;
    std::atomic<bool> is_reachable_ = true;
    /// Last, so that all it uses is there before it starts.
    std::thread thread_;
};

}  // namespace vw::land
