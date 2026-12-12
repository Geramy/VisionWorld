#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Menu/MenuLink.hpp>
#include <VWClientCore/Menu/HoldToOpen.hpp>

namespace vw::client {

/// Watches the hands for a pinch that is held, and tells the menu.
class HoldGesture {
public:
    /// Both must outlive this.
    HoldGesture(HandReader& hands, const MenuLink& menu) : hands_(hands), menu_(menu) {}

    /// Once a frame.
    void advance(float seconds);

    [[nodiscard]] const HoldRing& ring() const { return ring_; }

private:
    HandReader& hands_;
    const MenuLink& menu_;
    HoldToOpen hold_;
    HoldRing ring_;
};

}  // namespace vw::client
