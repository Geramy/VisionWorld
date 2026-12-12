#pragma once

namespace vw::client {

enum class WindowStep { None, Open, Close };

/// Decides when the app's window should open and close. Outside the world there must
/// always be one, or the player has nothing left to enter with. In the world there
/// must be none, unless the player opened the menu.
class WindowKeeper {
public:
    struct Scene {
        bool is_in_world = false;
        bool is_menu_open = false;
        bool has_window = false;
    };

    /// The system opens a window by itself when the app starts.
    static constexpr double kPatienceSeconds = 0.5;
    /// The system may ignore a request, so it is made again.
    static constexpr double kRetrySeconds = 2.0;

    /// Ask a few times a second, while the player can see the app. `now` is in
    /// seconds from any moment.
    [[nodiscard]] WindowStep next(const Scene& scene, double now);

private:
    bool was_in_world_ = false;
    WindowStep wanted_ = WindowStep::None;
    /// Not before this.
    double ask_at_ = 0.0;
};

}  // namespace vw::client
