#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// Pinches the small map every four seconds by itself, as the simulator has no hands.
/// "-ScriptedMap 0.2" at launch says for how many seconds.
class ScriptedMap {
public:
    explicit ScriptedMap(HandReader& hands);

    /// Call once a frame, before anyone reads the hands.
    void advance(float seconds, const std::optional<RoundTarget>& small);

private:
    HandReader& hands_;
    float pinch_seconds_;
    float now_ = 0.0F;
    std::uint32_t round_ = 0;
};

}  // namespace vw::client
