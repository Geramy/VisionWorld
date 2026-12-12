#pragma once

#import <CompositorServices/CompositorServices.h>
#import <Foundation/Foundation.h>
#import <simd/simd.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWHand) { VWHandUnknown, VWHandLeft, VWHandRight };

/// The whole world behind the entrance window.
@interface VWClientEngine : NSObject

/// Draws the world until the system closes the immersive space. Blocks, so call
/// it on a thread of its own. An empty address means no server.
- (void)runInLayer:(cp_layer_renderer_t)layer serverAddress:(NSString*)address
    NS_SWIFT_NAME(run(in:serverAddress:));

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
