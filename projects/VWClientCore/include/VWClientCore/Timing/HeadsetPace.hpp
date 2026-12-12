#pragma once

#include <cstddef>

namespace vw::client {

/// Guesses how long a headset's graphics chip needs for a picture that a Mac has drawn.
///
/// The guess rests on one measurement of old code: build 1755725 on a headset with an M5
/// needed 9.71 ms for open land without other people. A Mac draws that picture again, next
/// to the one in question, and compares. The headset took just as long with fewer things to
/// draw, so it had probably slowed its chip down, and at full speed it would have been
/// faster. Take the guess as the most that an M5 needs, until a second build was measured.
/// Nothing was measured on an M2.
class HeadsetPace {
public:
    /// At 90 pictures a second. The old build was late in every third or fourth of them.
    static constexpr double kFrameMs = 1000.0 / 90.0;

    struct Limits {
        /// What we aim for, so that an M2 has a chance too.
        double aim_ms;
        double too_slow_ms;
    };

    /// More than a full group in view at once is rare, so it may come closer to the edge.
    [[nodiscard]] static constexpr Limits limits(std::size_t people_in_view) {
        return people_in_view <= 100 ? Limits{6.0, 7.5} : Limits{7.5, 9.0};
    }

    /// `share` is how long the picture takes compared with the measured one.
    [[nodiscard]] static constexpr double expected_ms(double share) { return share * kMeasuredMs; }
    [[nodiscard]] static constexpr double share(double ms) { return ms / kMeasuredMs; }

private:
    static constexpr double kMeasuredMs = 9.71;
};

}  // namespace vw::client
