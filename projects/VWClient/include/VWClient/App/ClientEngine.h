#pragma once

#import <CompositorServices/CompositorServices.h>
#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// The whole world behind the entrance window.
@interface VWClientEngine : NSObject

/// Draws the world until the system closes the immersive space. Blocks, so call
/// it on a thread of its own. An empty address means no server.
- (void)runInLayer:(cp_layer_renderer_t)layer serverAddress:(NSString*)address
    NS_SWIFT_NAME(run(in:serverAddress:));

/// How the latest visit is going, in a sentence for the player. Any thread may ask.
@property(readonly) NSString* connectionText;

@end

NS_ASSUME_NONNULL_END
