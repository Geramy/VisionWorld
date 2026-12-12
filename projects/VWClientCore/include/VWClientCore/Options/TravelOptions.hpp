#pragma once

#include <VWClientCore/Options/OptionList.hpp>

#include <functional>

namespace vw::client {

/// The options that take the player to what they look at.
class TravelOptions {
public:
    /// Nearer than this they walk.
    static constexpr float kNearestMetres = 3.0F;

    /// `go` takes them there. A target with a player is a person, who may move meanwhile.
    static void add(OptionList& options, const std::function<void(const Target&)>& go);
};

}  // namespace vw::client
