#import <VWClient/App/ClientEngine.h>

#include <VWClient/App/Visit.hpp>
#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Debug/PhysicsMeasure.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Render/FrameLoop.hpp>
#include <VWClientCore/View/FrontKeeper.hpp>
#include <VWClientCore/View/PagePlace.hpp>

#include <optional>

namespace {

/// In the simulator the player's eyes are higher than the system believes.
vw::wire::Vec3 in_room(simd_float3 middle) {
    return {middle.x, middle.y + vw::client::HeadTracker::kMissingEyeHeight, middle.z};
}

}  // namespace

@implementation VWClientEngine {
    vw::client::HeadPose _head;
    vw::client::FrontKeeper _keeper;
    /// When the page last hung somewhere. 0 before that.
    NSTimeInterval _seen_at;
}

- (BOOL)runInLayer:(cp_layer_renderer_t)layer {
    vw::client::PhysicsMeasure::start_if_wanted();
    const auto visit = [self beginVisit];
    vw::client::WorldConnection connection{visit->door, visit->name, visit->report,
                                           visit->travels, visit->friends, visit->chat,
                                           visit->looks, visit->inventory, visit->rights,
                                           visit->files,  visit->away, visit->companion_wish, visit->scripts};
    return vw::client::FrameLoop{layer,        visit->hands, *visit->eye_level,
                                 connection,   visit->land->land(), *visit->sign,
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

- (void)pageOpens {
    _keeper.open();
    _seen_at = 0.0;
}

- (BOOL)pageMustComeFrom:(simd_float3)middle isInUse:(BOOL)isInUse {
    if (!vw::client::PagePlace::is_hung_up({middle.x, middle.y, middle.z})) {
        _seen_at = 0.0;
        return NO;
    }
    const auto now = NSProcessInfo.processInfo.systemUptime;
    const bool is_first = _seen_at == 0.0;
    const auto seconds = is_first ? 0.0 : now - _seen_at;
    _seen_at = now;
    const auto place = [self pagePlace:middle];
    const bool must_come = _keeper.update(in_room(middle), _head, isInUse, static_cast<float>(seconds));
    if (is_first || must_come) {
        vw::client::StartupLog::write("The page hangs " + place.in_words());
    }
    if (must_come) {
        _seen_at = 0.0;
    }
    return must_come;
}

- (BOOL)seesPageAt:(simd_float3)middle {
    return [self pagePlace:middle].is_in_front();
}

- (vw::client::PagePlace)pagePlace:(simd_float3)middle {
    if (const auto* head = self.menu.head->take()) {
        _head = *head;
    }
    return vw::client::PagePlace::of(in_room(middle), _head);
}

@end
