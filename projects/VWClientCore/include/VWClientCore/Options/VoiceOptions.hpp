#pragma once

#include <VWClientCore/Neighbours/NeighbourLink.hpp>
#include <VWClientCore/Options/OptionList.hpp>

#include <memory>

namespace vw::client {

/// Lets the player mute someone they look at, or everybody at once. Nobody is told.
class VoiceOptions {
public:
    static void add(OptionList& options, const std::shared_ptr<NeighbourLink>& neighbours);
};

}  // namespace vw::client
