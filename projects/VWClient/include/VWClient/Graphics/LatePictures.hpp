#pragma once

namespace vw::client {

/// Whether the graphics chip cannot keep up with what the player chose themselves. Then the app
/// only says so, as it leaves details out only while it chooses itself. Any thread may call it.
class LatePictures {
public:
    static void note(bool come_late);
    [[nodiscard]] static bool come();
    /// True once each time it begins.
    [[nodiscard]] static bool take_news();
};

}  // namespace vw::client
