#pragma once

namespace vw::client {

/// What the player chose for the small map. The app remembers it.
class MapSettings {
public:
    /// "-ShowMap NO" at launch hides it.
    [[nodiscard]] static bool is_shown();

    /// Whether only the button is there.
    [[nodiscard]] static bool is_folded();
    static void set_folded(bool is_folded);
};

}  // namespace vw::client
