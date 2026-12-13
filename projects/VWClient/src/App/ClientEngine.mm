#import <VWClient/App/ClientEngine.h>

#include <VWClient/App/Visit.hpp>
#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Debug/PhysicsMeasure.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Render/FrameLoop.hpp>
#include <VWClientCore/View/PagePlace.hpp>

#include <optional>

@implementation VWClientEngine {
    vw::client::HeadPose _head;
}

- (BOOL)runInLayer:(cp_layer_renderer_t)layer {
    vw::client::PhysicsMeasure::start_if_wanted();
    const auto visit = [self beginVisit];
    vw::client::WorldConnection connection{visit->door, visit->name, visit->report,
                                           visit->travels, visit->friends, visit->chat,
                                           visit->looks, visit->inventory, visit->rights,
                                           visit->files,  visit->away};
    return vw::client::FrameLoop{layer,        visit->hands, *visit->eye_level,
                                 connection,   visit->land->generator(), *visit->sign,
                                 self.menu,    visit->options->link(), *visit->previews,
                                 *visit->meter}
        .run();
}

- (void)pinch:(int64_t)pinch
         hand:(VWHand)hand
       isHeld:(BOOL)isHeld
           at:(simd_float3)position
  lookingFrom:(simd_float3)eyes
        along:(simd_float3)gaze
       onArea:(uint64_t)area
      seconds:(NSTimeInterval)seconds {
    static_assert(static_cast<int>(vw::client::Hand::Left) == VWHandLeft &&
                  static_cast<int>(vw::client::Hand::Right) == VWHandRight);
    std::optional<vw::client::Ray> ray;
    if (simd_length(gaze) > 0.0F) {
        const auto ahead = simd_normalize(gaze);
        ray = {{eyes.x, eyes.y, eyes.z}, {ahead.x, ahead.y, ahead.z}};
    }
    [self visit]->hands.pinch({.id = pinch,
                               .hand = static_cast<vw::client::Hand>(hand),
                               .is_held = static_cast<bool>(isHeld),
                               .seconds = seconds,
                               .x = position.x,
                               .y = position.y,
                               .z = position.z,
                               .ray = ray,
                               .area = area},
                              vw::client::ComfortSettings::walks_with());
}

- (BOOL)notePageAt:(simd_float3)middle {
    if (const auto* head = self.menu.head->take()) {
        _head = *head;
    }
    const auto height = middle.y + vw::client::HeadTracker::kMissingEyeHeight;
    const auto place = vw::client::PagePlace::of({middle.x, height, middle.z}, _head);
    vw::client::StartupLog::write("The page hangs " + place.in_words());
    return place.is_in_front();
}

@end
