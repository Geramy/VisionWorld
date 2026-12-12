#pragma once

namespace vw::client {

/// How large and how clear a name above someone's head is, from where it is seen.
struct TagLook {
    /// Further away than this nobody has a name.
    static constexpr float kMaxMetres = 25.0F;

    float height_metres;
    /// From 0 to 1.
    float opacity;

    /// `metres` is from the eye to the name. `scale` is the size of who bears it.
    [[nodiscard]] static TagLook at(float metres, float scale);
};

}  // namespace vw::client
