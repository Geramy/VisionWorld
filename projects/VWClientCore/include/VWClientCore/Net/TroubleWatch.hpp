#pragma once

#include <cstdint>
#include <optional>

namespace vw::client {

/// How the line to the server is, as far as the player cares.
enum class LinkHealth : std::uint8_t { Fine, Waiting, Broken };

/// Decides when trouble with the server is worth telling the player about. Short
/// hiccups are not, and words that were shown stay long enough to be read.
class TroubleWatch {
public:
    static constexpr double kBrokenSeconds = 1.0;
    static constexpr double kWaitingSeconds = 4.0;
    static constexpr double kReadingSeconds = 2.0;

    /// Ask a few times a second. `now` is in seconds from any moment.
    [[nodiscard]] bool is_worth_telling(LinkHealth health, double now);

private:
    std::optional<double> broken_since_;
    std::optional<double> not_fine_since_;
    std::optional<double> told_at_;
};

}  // namespace vw::client
