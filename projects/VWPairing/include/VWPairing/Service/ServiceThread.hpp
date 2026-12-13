#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace vw::pairing {

/// Runs a service on a thread of its own. Others send wishes and read how things stand, and
/// never wait for the network. `Service` has advance(now, date),
/// is_resting() and news().
template <typename Service>
class ServiceThread {
public:
    using News = decltype(std::declval<const Service&>().news());
    /// Gets the time in seconds, which only ever grows.
    using Wish = std::function<void(Service&, double now)>;

    /// `make` builds the service on that thread and returns a unique_ptr.
    template <typename Make>
    explicit ServiceThread(Make make)
        : thread_([this, make = std::move(make)](const std::stop_token& stop) { run(stop, make); }) {}

    void ask(Wish wish) {
        const std::lock_guard lock{mutex_};
        wishes_.push_back(std::move(wish));
    }
    [[nodiscard]] News news() const {
        const std::lock_guard lock{mutex_};
        return news_;
    }

private:
    static constexpr std::chrono::milliseconds kPause{20};
    /// While nobody waits for anything.
    static constexpr std::chrono::milliseconds kRest{200};

    template <typename Make>
    void run(const std::stop_token& stop, const Make& make) {
        const auto service = make();
        while (!stop.stop_requested()) {
            for (const auto& wish : take_wishes()) {
                wish(*service, now());
            }
            service->advance(now(), date());
            publish(service->news());
            std::this_thread::sleep_for(service->is_resting() ? kRest : kPause);
        }
    }

    [[nodiscard]] std::vector<Wish> take_wishes() {
        const std::lock_guard lock{mutex_};
        return std::exchange(wishes_, {});
    }
    void publish(News news) {
        const std::lock_guard lock{mutex_};
        news_ = std::move(news);
    }

    [[nodiscard]] static double now() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    [[nodiscard]] static std::uint64_t date() {
        return static_cast<std::uint64_t>(std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
    }

    mutable std::mutex mutex_;
    std::vector<Wish> wishes_;
    News news_{};
    std::jthread thread_;
};

}  // namespace vw::pairing
