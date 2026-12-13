#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/Movement/HeldPinchDiary.hpp>

namespace vw::client {

/// Writes into startup.log what each held pinch was like; see HeldPinchDiary.
class PinchLog {
public:
    /// `hands` must outlive this.
    explicit PinchLog(HandReader& hands) : hands_(hands) {}

    /// Call it once a frame.
    void watch(const HeadPose& head, float seconds);

private:
    static void write(HeldPinchDiary& diary, const std::optional<Pinch>& pinch, const HeadPose& head,
                      float seconds);

    HandReader& hands_;
    HeldPinchDiary walking_;
    HeldPinchDiary other_;
};

}  // namespace vw::client
