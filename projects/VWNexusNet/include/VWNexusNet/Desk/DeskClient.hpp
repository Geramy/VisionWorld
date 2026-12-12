#pragma once

#include <VWNexusNet/Desk/DeskSettings.hpp>

#include <chrono>
#include <string>

namespace vw::nexus {

/// The app's side of the desk.
class DeskClient {
public:
    /// A Nexus invite to the world. Throws client::WorldBusy when the desk asks to
    /// come back, and std::runtime_error with the reason when there is no invite or
    /// when whoever answers is not the owner of the world.
    [[nodiscard]] static std::string ask_for_invite(const DeskSettings& desk,
                                                    std::chrono::seconds timeout);
};

}  // namespace vw::nexus
