#pragma once

#import <CompositorServices/CompositorServices.h>
#import <Foundation/Foundation.h>
#import <simd/simd.h>

#import <VWClient/App/WorldEngine.h>
#import <VWClient/Menu/GrownRow.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWHand) { VWHandUnknown, VWHandLeft, VWHandRight };

/// The world as a headset shows it.
@interface VWClientEngine : VWWorldEngine

/// Draws the world until the system closes the immersive space. Blocks, so call
/// it on a thread of its own. NO when the space closed before anything was drawn.
- (BOOL)runInLayer:(cp_layer_renderer_t)layer NS_SWIFT_NAME(run(in:));

/// What a pinching hand does, in metres in the player's room. `eyes` and `gaze` say
/// where the player looks from and which way; `gaze` is zero when the system does not
/// tell. Main thread only.
- (void)pinch:(int64_t)pinch
         hand:(VWHand)hand
       isHeld:(BOOL)isHeld
           at:(simd_float3)position
  lookingFrom:(simd_float3)eyes
        along:(simd_float3)gaze
      seconds:(NSTimeInterval)seconds;

/// The row of buttons as the system shows it.
@property(readonly) VWGrownRow* grownRow;

@end

NS_ASSUME_NONNULL_END
