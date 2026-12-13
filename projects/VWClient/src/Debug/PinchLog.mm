#include <VWClient/Debug/PinchLog.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {

void PinchLog::watch(const HeadPose& head, float seconds) {
    // Also pinches that opened the options or hold a map.
    const auto& claims = hands_.claims();
    const auto& free = claims.unclaimed();
    const auto& taken = claims.claimed();
    write(walking_, free.walking ? free.walking : taken.walking, head, seconds);
    write(other_, free.other ? free.other : taken.other, head, seconds);
}

void PinchLog::write(HeldPinchDiary& diary, const std::optional<Pinch>& pinch, const HeadPose& head,
                     float seconds) {
    if (auto line = diary.update(pinch, head, seconds)) {
        // Writing takes longer than a frame may wait.
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
          StartupLog::write(*line);
        });
    }
}

}  // namespace vw::client
