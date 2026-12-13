#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <optional>

namespace vw::client {

/// What the player chose for the maps. The app remembers it.
class MapSettings {
public:
    /// "-ShowMap NO" at launch hides it where there is no menu bar.
    [[nodiscard]] static bool is_shown();

    /// Whether only the button is there.
    [[nodiscard]] static bool is_folded();
    static void set_folded(bool is_folded);

    /// The place that the player marked.
    [[nodiscard]] static std::optional<wire::WorldPosition> mark();
    static void set_mark(const std::optional<wire::WorldPosition>& place);
};

}  // namespace vw::client
