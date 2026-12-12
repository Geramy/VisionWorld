#pragma once

#include <VWLand/Storage/ILandStore.hpp>

#include <algorithm>
#include <chrono>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

namespace vw::bot {

/// Passes everything on to another store, writes down how long each change took, and can
/// be as slow as a database in trouble.
template <typename Inner>
class TimedStore : public land::ILandStore<TimedStore<Inner>> {
public:
    using Duration = std::chrono::steady_clock::duration;

    TimedStore(std::shared_ptr<Inner> inner, std::chrono::milliseconds pause)
        : inner_(std::move(inner)), pause_(pause) {}

    /// Of the changes since the last call.
    [[nodiscard]] std::vector<Duration> take_times() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(times_, {});
    }

private:
    friend class land::ILandStore<TimedStore>;

    [[nodiscard]] std::optional<land::LandChanges> do_load(std::uint16_t server) {
        return inner_->load(server);
    }

    [[nodiscard]] land::Saving do_save(const land::LandChanges& changes) {
        const auto start = std::chrono::steady_clock::now();
        std::this_thread::sleep_for(pause_);
        const auto result = inner_->save(changes);
        const std::scoped_lock lock{mutex_};
        times_.push_back(std::chrono::steady_clock::now() - start);
        return result;
    }

    std::shared_ptr<Inner> inner_;
    std::chrono::milliseconds pause_;
    std::mutex mutex_;
    std::vector<Duration> times_;
};

}  // namespace vw::bot
