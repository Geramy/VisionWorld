#pragma once

#include <chrono>

namespace vw::nexus {

/// When a program asks for its next certificate, and when it has to warn that it still
/// shows an old one.
class CertificateAge {
public:
    using Clock = std::chrono::steady_clock;

    static constexpr std::chrono::hours kNext{24};
    static constexpr std::chrono::seconds kRetry{2};
    static constexpr std::chrono::hours kNextWarning{24};

    explicit CertificateAge(std::chrono::days old) : old_(old) {}

    [[nodiscard]] bool is_due(Clock::time_point now) const { return now >= next_; }

    void renewed(Clock::time_point now) {
        next_ = now + kNext;
        next_warning_ = now + old_;
    }
    /// The keeper gave none.
    void failed(Clock::time_point now) { next_ = now + kRetry; }

    /// True once a day while it is too old.
    [[nodiscard]] bool should_warn(Clock::time_point now) {
        if (now < next_warning_) {
            return false;
        }
        next_warning_ = now + kNextWarning;
        return true;
    }

private:
    std::chrono::days old_;
    Clock::time_point next_ = Clock::time_point::min();
    /// Before the first certificate the program is not open at all, and says so.
    Clock::time_point next_warning_ = Clock::time_point::min();
};

}  // namespace vw::nexus
