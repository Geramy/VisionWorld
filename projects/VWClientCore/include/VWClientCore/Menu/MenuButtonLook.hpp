#pragma once

namespace vw::client {

/// How large the menu's button is.
struct MenuButtonLook {
    /// 2.6 degrees across, like the folded map. Eyes need at least 1.4, which is 60 points.
    static constexpr float kRadiusMetres = 0.04F;
};

}  // namespace vw::client
