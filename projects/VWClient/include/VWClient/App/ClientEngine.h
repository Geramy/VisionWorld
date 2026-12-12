#pragma once

#import <CompositorServices/CompositorServices.h>
#import <Foundation/Foundation.h>
#import <simd/simd.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWHand) { VWHandUnknown, VWHandLeft, VWHandRight };

/// The whole world behind the entrance window.
@interface VWClientEngine : NSObject

/// Draws the world until the system closes the immersive space. Blocks, so call
/// it on a thread of its own. NO when the space closed before anything was drawn.
- (BOOL)runInLayer:(cp_layer_renderer_t)layer NS_SWIFT_NAME(run(in:));

/// Adds a line to the start-up log. Any thread may call it.
+ (void)log:(NSString*)line;

/// What a pinching hand does, in metres in the player's room. Main thread only.
- (void)pinch:(int64_t)pinch
         hand:(VWHand)hand
       isHeld:(BOOL)isHeld
           at:(simd_float3)position
      seconds:(NSTimeInterval)seconds;

/// How the latest visit is going, in a sentence for the player. Any thread may ask.
@property(readonly) NSString* connectionText;

@end

NS_ASSUME_NONNULL_END
