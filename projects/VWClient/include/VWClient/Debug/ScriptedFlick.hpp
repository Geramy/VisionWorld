#pragma once

#include <VWClient/Input/HandReader.hpp>

#include <cstdint>

namespace vw::client {

/// Flicks by itself, as the simulator has no hands. Launch with "-ScriptedFlick 8
/// -WalkOnAfterFlick YES" to do so every eight seconds. Half way, a quick pinch stops.
class ScriptedFlick {
public:
    explicit ScriptedFlick(HandReader& hands);

    /// Moves on by one frame, before anyone reads the pinches.
    void advance(float seconds);

private:
    HandReader& hands_;
    float every_seconds_;
    float now_ = 0.0F;
    std::uint32_t round_ = 0;
};

}  // namespace vw::client
