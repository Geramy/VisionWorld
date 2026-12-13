#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClientCore/Movement/HeldPinchDiary.hpp>

#include <span>
#include <string_view>
#include <vector>

namespace vw::client {

/// Writes into startup.log what each pinch was like and what came of it; see HeldPinchDiary.
class PinchLog {
public:
    /// `hands` must outlive this.
    explicit PinchLog(HandReader& hands) : hands_(hands) {}

    /// Call it once a frame, after everyone had the pinches. `buttons` are all round ones, the
    /// first of them those of `looks`.
    void watch(const HeadPose& head, std::span<const ButtonGroup::Place> buttons,
               std::span<const ButtonLook> looks, const WalkFacts& walk, float seconds);

private:
    static void write(HeldPinchDiary& diary, const std::optional<Pinch>& pinch,
                      const HeldPinchDiary::Scene& scene, float seconds);

    HandReader& hands_;
    HeldPinchDiary walking_;
    HeldPinchDiary other_;
    std::vector<std::string_view> names_;
};

}  // namespace vw::client
