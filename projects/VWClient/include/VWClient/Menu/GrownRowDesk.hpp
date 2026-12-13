#pragma once

#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClient/Menu/MenuLink.hpp>
#include <VWClientCore/Hud/ButtonGroup.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <memory>
#include <span>
#include <vector>

namespace vw::client {

/// The drawing thread's end of a GrownRowLink.
class GrownRowDesk {
public:
    explicit GrownRowDesk(const MenuLink& menu);

    /// Call once a frame, before it is drawn. Returns whether the system shows the buttons.
    bool look();
    /// What look() found.
    [[nodiscard]] bool hangs() const { return hangs_; }

    /// Call after that, with where the buttons are for the eyes and how they look.
    void tell(const HeadPose& head, std::span<const ButtonGroup::Place> places,
              std::span<const ButtonLook> looks);

private:
    std::shared_ptr<GrownRowLink> link_;
    std::vector<SideButtons::Shown> shown_;
    bool hangs_ = false;
};

}  // namespace vw::client
