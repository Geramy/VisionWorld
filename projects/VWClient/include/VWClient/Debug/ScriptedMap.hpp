#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Options/OptionsMoment.hpp>
#include <VWClientCore/Map/LargeMap.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <optional>

namespace vw::client {

/// Uses the maps as a player's hands would, for trying them out where there are no
/// hands. Launch with "-ScriptedMap YES -MapUnfolded YES".
class ScriptedMap {
public:
    explicit ScriptedMap(HandReader& hands);

    /// Moves on by one frame, before anyone reads the pinches. `small` is the small map
    /// while it is shown.
    void advance(float seconds, const std::optional<RoundTarget>& small, const LargeMap& large,
                 const HeadPose& head, const std::optional<OptionsMoment>& options);

private:
    [[nodiscard]] HeldPinches hold(const std::optional<RoundTarget>& small, const LargeMap& large,
                                   const HeadPose& head,
                                   const std::optional<OptionsMoment>& options);

    HandReader& hands_;
    bool is_on_;
    float now_ = 0.0F;
    /// The step of the script whose pinches are held, and the last number given to one.
    std::size_t step_ = 0;
    std::uint32_t last_number_ = 0;
};

}  // namespace vw::client
