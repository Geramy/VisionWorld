#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <stop_token>

namespace vw::client {

/// Between the app, which hears from the system that it is about to be stopped or that the
/// network is another one, and the thread that keeps the connection. The system takes the
/// sockets of a stopped app away without an error, so the visit ends before that, and
/// everything is opened anew afterwards.
class AwayLink {
public:
    using TimePoint = std::chrono::steady_clock::time_point;

    /// A thread that was not asked for so long stood still, and the whole app with it.
    static constexpr std::chrono::seconds kStoodStill{2};

    /// For the app, on any thread.
    /// Returns once the visit has ended, or after `patience`.
    void sleep(std::chrono::milliseconds patience);
    void wake();
    /// Ends the visit to begin another one at once, on new connections.
    void renew();
    /// The world is being drawn. An app that does so a second after it was told to sleep is
    /// awake. Costs nothing, so call it for every picture.
    void draws();

    /// For the thread of the connection.
    /// While this lives there may be open connections.
    class Stay {
    public:
        explicit Stay(AwayLink& link);
        ~Stay();
        Stay(const Stay&) = delete;
        Stay& operator=(const Stay&) = delete;

        /// The connection is open now, which may have taken long.
        void begin();
        /// Ask many times a second. False when the visit has to end.
        [[nodiscard]] bool may_go_on(TimePoint now);
        /// Whether that was the reason.
        [[nodiscard]] bool was_called_off() const { return was_called_off_; }

    private:
        AwayLink& link_;
        unsigned renewals_;
        TimePoint asked_at_;
        bool was_called_off_ = false;
    };

    /// Returns when the app is awake, or should stop. An app that stood still meanwhile is
    /// awake, whether the system says so or not.
    void wait_until_awake(const std::stop_token& stop);
    /// The same after `time`, or sooner when the app wakes up or the network changes.
    void pause(const std::stop_token& stop, std::chrono::milliseconds time);

private:
    static constexpr std::chrono::seconds kLastPictures{1};

    std::mutex mutex_;
    std::condition_variable_any changed_;
    std::atomic<bool> is_asleep_ = false;
    TimePoint asleep_since_;
    bool has_visit_ = false;
    unsigned renewals_ = 0;
};

}  // namespace vw::client
