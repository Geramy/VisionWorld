#pragma once

#include <VWInventory/Office/StoreErrands.hpp>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

namespace vw::inventory {

/// Uses a store on a thread of its own, one errand after the other, so that a slow store
/// never holds up the world. While it does not answer, errands wait and are tried again.
template <typename Store>
class StoreThread {
public:
    static constexpr std::size_t kMaxWaiting = 1'000;

    /// From here on only this thread uses the store.
    explicit StoreThread(std::shared_ptr<Store> store, std::size_t max_waiting = kMaxWaiting)
        : store_(std::move(store)), max_waiting_(max_waiting), thread_([this] { work(); }) {}

    /// What still waits is not done. Call `drain` first to have it done.
    ~StoreThread() {
        {
            const std::scoped_lock lock{mutex_};
            is_stopping_ = true;
        }
        changed_.notify_all();
        thread_.join();
    }

    StoreThread(const StoreThread&) = delete;
    StoreThread& operator=(const StoreThread&) = delete;

    [[nodiscard]] bool has_room() const {
        const std::scoped_lock lock{mutex_};
        return waiting_.size() < max_waiting_;
    }

    void add(StoreErrand errand) {
        {
            const std::scoped_lock lock{mutex_};
            waiting_.push_back(std::move(errand));
        }
        changed_.notify_all();
    }

    /// In the order in which the errands were added.
    [[nodiscard]] std::vector<StoreNews> take_news() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(news_, {});
    }

    /// Waits until everything is done. False when that takes too long.
    [[nodiscard]] bool drain(std::chrono::milliseconds timeout) {
        std::unique_lock lock{mutex_};
        return changed_.wait_for(lock, timeout, [&] { return waiting_.empty(); });
    }

private:
    static constexpr std::chrono::milliseconds kFirstPause{50};
    static constexpr std::chrono::milliseconds kLongestPause{2'000};

    void work() {
        std::unique_lock lock{mutex_};
        while (true) {
            changed_.wait(lock, [&] { return is_stopping_ || !waiting_.empty(); });
            auto pause = kFirstPause;
            std::optional<StoreNews> news;
            while (!is_stopping_) {
                // Nobody else takes it out, and adding more does not move it.
                const auto& errand = waiting_.front();
                lock.unlock();
                news = std::visit([&](const auto& one) { return run(one); }, errand);
                lock.lock();
                if (news) {
                    break;
                }
                changed_.wait_for(lock, pause, [&] { return is_stopping_; });
                pause = std::min(pause * 2, kLongestPause);
            }
            if (!news) {
                return;
            }
            waiting_.pop_front();
            news_.push_back(*std::move(news));
            changed_.notify_all();
        }
    }

    [[nodiscard]] std::optional<StoreNews> run(const LoadErrand& errand) {
        auto stored = store_->load(errand.owner);
        return stored ? std::optional<StoreNews>{Loaded{errand.owner, *std::move(stored)}}
                      : std::nullopt;
    }
    [[nodiscard]] std::optional<StoreNews> run(const SaveErrand& errand) {
        const auto result = store_->save(*errand.change);
        return result == land::Saving::Unreachable
                   ? std::nullopt
                   : std::optional<StoreNews>{Saved{errand.change->owner, result}};
    }
    [[nodiscard]] std::optional<StoreNews> run(const ReadErrand& errand) {
        auto bytes = store_->read(errand.hash);
        return bytes ? std::optional<StoreNews>{WasRead{errand.ticket, *std::move(bytes)}}
                     : std::nullopt;
    }
    [[nodiscard]] std::optional<StoreNews> run(const ClearErrand& errand) {
        return store_->clear_after(errand.gone) ? std::optional<StoreNews>{Cleared{}}
                                                : std::nullopt;
    }

    [[nodiscard]] std::optional<StoreNews> run(const UnusedErrand& errand) {
        auto unused = store_->unused_of(errand.models);
        return unused ? std::optional<StoreNews>{FoundUnused{*std::move(unused)}} : std::nullopt;
    }

    std::shared_ptr<Store> store_;
    std::size_t max_waiting_;
    mutable std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<StoreErrand> waiting_;
    std::vector<StoreNews> news_;
    bool is_stopping_ = false;
    /// Last, so that all it uses is there before it starts.
    std::thread thread_;
};

}  // namespace vw::inventory
