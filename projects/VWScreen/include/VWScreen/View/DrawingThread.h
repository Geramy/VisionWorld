#pragma once

#import <QuartzCore/QuartzCore.h>

NS_ASSUME_NONNULL_BEGIN

typedef void (^VWPaint)(id<CAMetalDrawable> drawable, CFTimeInterval shownAt);

/// Draws into a layer in the rhythm of the screen that shows it, on a thread of its own.
@interface VWDrawingThread : NSObject

/// `painter` is called once, on the new thread, for what then draws each frame.
- (instancetype)initWithLayer:(CAMetalLayer*)layer
                      painter:(VWPaint (^)(void))painter NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

/// Returns when the last frame is done and the painter is gone.
- (void)finish;

@property BOOL isPaused;

@end

NS_ASSUME_NONNULL_END
