#pragma once

#include <VWNature/Land/Need.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

namespace vw::nature {

/// Works out areas on a thread of its own and keeps the ones used last. Any thread may
/// ask it.
template <typename Id, typename Area>
class AreaKeeper {
public:
    /// Nobody needs more at once. One for later pushes out an older one, and one for now has
    /// to be repeated until there is room.
    static constexpr std::size_t kMaxWanted = 32;
    /// Who needs an area now asks again and again. After this long without that, they left
    /// or went on.
    static constexpr std::chrono::milliseconds kForgottenAfter{1'000};

    /// Null when the second argument became true meanwhile.
    using Make = std::function<std::shared_ptr<const Area>(const Id&, const std::atomic<bool>&)>;

    AreaKeeper(Make make, std::size_t max_areas) : make_(std::move(make)), max_areas_(max_areas) {}

    /// Gives up what it is working on.
    ~AreaKeeper() {
        {
            const std::scoped_lock lock{mutex_};
            is_stopping_ = true;
        }
        changed_.notify_all();
        if (thread_.joinable()) {
            thread_.join();
        }
    }

    AreaKeeper(const AreaKeeper&) = delete;
    AreaKeeper& operator=(const AreaKeeper&) = delete;

    /// True when find() and get() give it at once. Does not ask for it.
    [[nodiscard]] bool has(const Id& id) {
        const std::scoped_lock lock{mutex_};
        return areas_.contains(id);
    }

    /// Null while the area is not ready. Asks for it then, and never waits.
    [[nodiscard]] std::shared_ptr<const Area> find(const Id& id, Need need) {
        const std::scoped_lock lock{mutex_};
        auto area = take_out(id);
        if (!area) {
            ask_for(id, need);
        }
        return area;
    }

    /// Waits until the area is ready.
    [[nodiscard]] std::shared_ptr<const Area> get(const Id& id) {
        std::unique_lock lock{mutex_};
        ++waiting_;
        auto area = take_out(id);
        while (!area) {
            // Asked for each time, as others may have pushed it out again meanwhile.
            ask_for(id, Need::Now);
            changed_.wait(lock);
            area = take_out(id);
        }
        --waiting_;
        return area;
    }

    /// Waits until nobody's question is open.
    void finish() {
        std::unique_lock lock{mutex_};
        ++waiting_;
        changed_.wait(lock, [this] {
            return !making_ && std::ranges::all_of(wanted_, [](const auto& queue) { return queue.empty(); });
        });
        --waiting_;
    }

private:
    struct Kept {
        std::shared_ptr<const Area> area;
        std::uint64_t last_use = 0;
    };

    struct Wish {
        Id id;
        std::chrono::steady_clock::time_point asked_at;
    };

    [[nodiscard]] std::shared_ptr<const Area> take_out(const Id& id) {
        const auto found = areas_.find(id);
        if (found == areas_.end()) {
            return nullptr;
        }
        found->second.last_use = ++use_count_;
        return found->second.area;
    }

    void ask_for(const Id& id, Need need) {
        if (making_ == id) {
            return;
        }
        const Wish wish{id, std::chrono::steady_clock::now()};
        auto& [now, later] = wanted_;
        if (const auto known = std::ranges::find(now, id, &Wish::id); known != now.end()) {
            known->asked_at = wish.asked_at;
            return;
        }
        const auto was_for_later = std::ranges::find(later, id, &Wish::id);
        if (need == Need::Later && was_for_later != later.end()) {
            return;
        }
        if (need == Need::Now) {
            drop_forgotten();
            if (now.size() >= kMaxWanted) {
                return;
            }
            if (was_for_later != later.end()) {
                later.erase(was_for_later);
            }
            now.push_back(wish);
        } else {
            if (later.size() >= kMaxWanted) {
                later.pop_front();
            }
            later.push_back(wish);
        }
        if (!thread_.joinable()) {
            thread_ = std::thread{[this] { work(); }};
        }
        changed_.notify_all();
    }

    void drop_forgotten() {
        if (waiting_ > 0) {
            return;
        }
        const auto oldest = std::chrono::steady_clock::now() - kForgottenAfter;
        std::erase_if(wanted_.front(), [&](const Wish& wish) { return wish.asked_at < oldest; });
    }

    void work() {
        std::unique_lock lock{mutex_};
        while (true) {
            auto& [now, later] = wanted_;
            changed_.wait(lock, [&] { return is_stopping_ || !now.empty() || !later.empty(); });
            if (is_stopping_) {
                return;
            }
            drop_forgotten();
            if (now.empty() && later.empty()) {
                continue;
            }
            auto& queue = now.empty() ? later : now;
            const auto id = queue.front().id;
            queue.pop_front();
            making_ = id;
            lock.unlock();
            auto area = make_(id, is_stopping_);
            lock.lock();
            making_.reset();
            if (area) {
                drop_longest_unused();
                areas_.insert_or_assign(id, Kept{std::move(area), ++use_count_});
            }
            changed_.notify_all();
        }
    }

    void drop_longest_unused() {
        while (!areas_.empty() && areas_.size() >= max_areas_) {
            areas_.erase(std::ranges::min_element(areas_, {}, [](const auto& entry) { return entry.second.last_use; }));
        }
    }

    Make make_;
    std::size_t max_areas_;

    std::mutex mutex_;
    std::condition_variable changed_;
    std::map<Id, Kept> areas_;
    /// By need. Nothing for later is begun while something is needed now.
    std::array<std::deque<Wish>, 2> wanted_;
    /// How many threads wait until something is ready. They do not ask again meanwhile.
    std::size_t waiting_ = 0;
    std::optional<Id> making_;
    std::uint64_t use_count_ = 0;
    std::atomic<bool> is_stopping_ = false;
    /// Started by the first question, as many worlds never ask one.
    std::thread thread_;
};

}  // namespace vw::nature
