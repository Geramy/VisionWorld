#include <VWServer/Nature/AreaLibrary.hpp>

#include <algorithm>
#include <utility>

namespace vw::server {

AreaLibrary::AreaLibrary(std::uint64_t seed, std::size_t max_areas)
    : plan_(seed), hill_(seed), fine_(seed), max_areas_(max_areas) {}

AreaLibrary::~AreaLibrary() {
    {
        const std::scoped_lock lock{mutex_};
        is_stopping_ = true;
    }
    changed_.notify_all();
    if (thread_.joinable()) {
        thread_.join();
    }
}

std::shared_ptr<const LandArea> AreaLibrary::find(const LandAreaId& id, Need need) {
    const std::scoped_lock lock{mutex_};
    auto area = take_out(id);
    if (!area) {
        ask_for(id, need);
    }
    return area;
}

std::shared_ptr<const LandArea> AreaLibrary::get(const LandAreaId& id) {
    std::unique_lock lock{mutex_};
    auto area = take_out(id);
    while (!area) {
        // Asked for each time, as others may have pushed it out again meanwhile.
        ask_for(id, Need::Now);
        changed_.wait(lock);
        area = take_out(id);
    }
    return area;
}

void AreaLibrary::finish() {
    std::unique_lock lock{mutex_};
    changed_.wait(lock, [this] {
        return !making_ && std::ranges::all_of(wanted_, [](const auto& queue) {
            return queue.empty();
        });
    });
}

std::shared_ptr<const LandArea> AreaLibrary::take_out(const LandAreaId& id) {
    const auto found = areas_.find(id);
    if (found == areas_.end()) {
        return nullptr;
    }
    found->second.last_use = ++use_count_;
    return found->second.area;
}

void AreaLibrary::ask_for(const LandAreaId& id, Need need) {
    if (making_ == id) {
        return;
    }
    auto& [now, later] = wanted_;
    if (std::ranges::find(now, id) != now.end()) {
        return;
    }
    const auto was_for_later = std::ranges::find(later, id);
    if (need == Need::Later && was_for_later != later.end()) {
        return;
    }
    if (was_for_later != later.end()) {
        later.erase(was_for_later);
    }
    auto& queue = need == Need::Now ? now : later;
    if (queue.size() >= kMaxWanted) {
        queue.pop_front();
    }
    queue.push_back(id);
    if (!thread_.joinable()) {
        thread_ = std::thread{[this] { work(); }};
    }
    changed_.notify_all();
}

void AreaLibrary::work() {
    std::unique_lock lock{mutex_};
    while (true) {
        auto& [now, later] = wanted_;
        changed_.wait(lock, [&] { return is_stopping_ || !now.empty() || !later.empty(); });
        if (is_stopping_) {
            return;
        }
        auto& queue = now.empty() ? later : now;
        const auto id = queue.front();
        queue.pop_front();
        making_ = id;
        lock.unlock();
        auto area = LandArea::make(plan_, hill_, fine_, id, is_stopping_);
        lock.lock();
        making_.reset();
        if (area) {
            drop_longest_unused();
            areas_.insert_or_assign(id, Kept{std::move(area), ++use_count_});
        }
        changed_.notify_all();
    }
}

void AreaLibrary::drop_longest_unused() {
    while (!areas_.empty() && areas_.size() >= max_areas_) {
        areas_.erase(std::ranges::min_element(
            areas_, {}, [](const auto& entry) { return entry.second.last_use; }));
    }
}

}  // namespace vw::server
