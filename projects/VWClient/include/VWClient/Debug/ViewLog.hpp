#pragma once

#include <VWClientCore/Hud/EyeWindow.hpp>
#include <VWClientCore/Hud/HudFrame.hpp>
#include <VWClientCore/Hud/HudLayout.hpp>

#import <CompositorServices/CompositorServices.h>

#include <span>

namespace vw::client {

/// Writes into startup.log, once, how much each eye sees and how fine the picture is
/// towards the sides. Only a headset knows either.
class ViewLog {
public:
    void write_once(cp_drawable_t drawable, std::span<const EyeWindow> eyes, const HudFrame& hud,
                    const HudLayout& layout);

private:
    bool is_written_ = false;
};

}  // namespace vw::client
