#pragma once

#include <VWClientCore/Menu/WindowKeeper.hpp>

namespace vw::client {

/// Decides when to open and close the box in which the system shows the row of buttons. The
/// box cannot move, so for a player who has turned out of it for good it closes and opens anew
/// in front of them.
class VolumeKeeper {
public:
    struct Scene {
        bool is_wanted = false;
        bool has_volume = false;
        /// Whether the row hangs in it, or is not to be seen anyway.
        bool is_useful = false;
    };

    static constexpr double kPatienceSeconds = 2.0;
    /// Each time that the new one was useless too, it waits twice as long as before.
    static constexpr double kFirstWaitSeconds = 6.0;

    /// Ask a few times a second. `now` is in seconds from any moment.
    [[nodiscard]] WindowStep next(const Scene& scene, double now);

private:
    /// When it was last useful, or opened.
    double useful_at_ = 0.0;
    double ask_at_ = 0.0;
    double wait_ = kFirstWaitSeconds;
    double replace_at_ = 0.0;
};

}  // namespace vw::client
