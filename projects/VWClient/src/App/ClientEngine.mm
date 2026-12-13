#import <VWClient/App/ClientEngine.h>

#include <VWClient/App/Visit.hpp>
#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Menu/GrownRowBridge.hpp>
#include <VWClient/Render/FrameLoop.hpp>

#include <optional>

@implementation VWClientEngine

- (instancetype)init {
    if (self = [super init]) {
        _grownRow = [[VWGrownRow alloc] initWithLink:self.menu.grown_row];
    }
    return self;
}

- (BOOL)runInLayer:(cp_layer_renderer_t)layer {
    const auto visit = [self beginVisit];
    vw::client::WorldConnection connection{visit->door, visit->name, visit->report,
                                           visit->travels, visit->friends, visit->chat,
                                           visit->looks, visit->inventory};
    return vw::client::FrameLoop{layer,        visit->hands, *visit->eye_level,
                                 connection,   visit->land->generator(), *visit->sign,
                                 self.menu,    visit->options->link()}
        .run();
}

- (void)pinch:(int64_t)pinch
         hand:(VWHand)hand
       isHeld:(BOOL)isHeld
           at:(simd_float3)position
  lookingFrom:(simd_float3)eyes
        along:(simd_float3)gaze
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
                               .ray = ray},
                              vw::client::ComfortSettings::walks_with());
}

@end
