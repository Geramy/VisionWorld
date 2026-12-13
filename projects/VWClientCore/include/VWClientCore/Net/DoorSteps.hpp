#pragma once

#include <chrono>
#include <exception>
#include <functional>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace vw::client {

/// How far somebody has come on the way into the world, for those who wait for it on
/// another thread. For any thread.
class DoorSteps {
public:
    using Log = std::function<void(std::string_view line)>;
    using TimePoint = std::chrono::steady_clock::time_point;

    /// Ends a way in that nobody waits for any more. No std::runtime_error, so nobody
    /// takes it for a reason to try once more.
    struct GivenUp : std::exception {
        [[nodiscard]] const char* what() const noexcept override { return "given up"; }
    };

    struct Last {
        std::string step;
        unsigned number = 0;
    };

    explicit DoorSteps(Log log) : log_(std::move(log)) {}

    /// Say it before each thing that may take long. Throws GivenUp.
    void tell(std::string_view step);
    /// Every later step fails.
    void give_up();
    /// Writes each step down once only, for somebody who tries twice a second while there is
    /// no network.
    void hush(bool is_quiet);
    [[nodiscard]] Last last() const;

private:
    Log log_;
    mutable std::mutex mutex_;
    Last last_;
    bool is_given_up_ = false;
    bool is_quiet_ = false;
    std::set<std::string, std::less<>> said_;
};

}  // namespace vw::client
