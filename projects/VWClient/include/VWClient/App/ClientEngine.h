#pragma once

#import <CompositorServices/CompositorServices.h>
#import <Foundation/Foundation.h>
#import <simd/simd.h>

#import <VWClient/App/WorldEngine.h>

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
/// `area` is the one of GazeAreas that it began on, or 0.
- (void)pinch:(int64_t)pinch
         hand:(VWHand)hand
       isHeld:(BOOL)isHeld
           at:(simd_float3)position
  lookingFrom:(simd_float3)eyes
        along:(simd_float3)gaze
       onArea:(uint64_t)area
      seconds:(NSTimeInterval)seconds;

/// Call it when the player opens a page, but not when it only comes after them.
- (void)pageOpens;

/// Call it a few times a second with where the window with a page hangs, in metres in the
/// player's room. YES when it must come in front of them now; see FrontKeeper.
- (BOOL)pageMustComeFrom:(simd_float3)middle isInUse:(BOOL)isInUse;

/// Whether the player sees a page there without turning.
- (BOOL)seesPageAt:(simd_float3)middle;

@end

NS_ASSUME_NONNULL_END
