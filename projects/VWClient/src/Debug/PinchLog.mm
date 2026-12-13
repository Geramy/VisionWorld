#include <VWClient/Debug/PinchLog.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <iterator>

namespace vw::client {

void PinchLog::watch(const HeadPose& head, std::span<const ButtonGroup::Place> buttons,
                     std::span<const ButtonLook> looks, const WalkFacts& walk, float seconds) {
    names_.clear();
    std::ranges::transform(looks, std::back_inserter(names_), [](const ButtonLook& look) {
        return SideButtons::kAll[look.number].name;
    });
    names_.resize(buttons.size(), "microphone");
    const auto& claims = hands_.claims();
    const auto& free = claims.unclaimed();
    const auto& taken = claims.claimed();
    const auto tell = [&](HeldPinchDiary& diary, const std::optional<Pinch>& pinch, bool may_walk) {
        write(diary, pinch,
              {.head = head,
               .buttons = buttons,
               .names = names_,
               .taker = pinch ? claims.taker_of(pinch->number) : std::string_view{},
               .walk = may_walk ? walk : WalkFacts{}},
              seconds);
    };
    const auto& walking = free.walking ? free.walking : taken.walking;
    const auto& other = free.other ? free.other : taken.other;
    tell(walking_, walking, true);
    // With one hand for both, this one walks while the other does nothing.
    tell(other_, other, !walking);
}

void PinchLog::write(HeldPinchDiary& diary, const std::optional<Pinch>& pinch,
                     const HeldPinchDiary::Scene& scene, float seconds) {
    if (auto line = diary.update(pinch, scene, seconds)) {
        // Writing takes longer than a frame may wait.
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
          StartupLog::write(*line);
        });
    }
}

}  // namespace vw::client
