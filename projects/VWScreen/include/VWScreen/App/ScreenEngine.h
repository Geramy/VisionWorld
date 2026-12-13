#pragma once

#import <QuartzCore/QuartzCore.h>
#include <stdbool.h>

#import <VWClient/App/WorldEngine.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWWalkKey) {
    VWWalkKeyForward,
    VWWalkKeyBack,
    VWWalkKeyLeft,
    VWWalkKeyRight,
    VWWalkKeyRun
};

/// Where a thumb has pushed the stick, in points.
typedef struct {
    bool isHeld;
    /// Only while it is held, and at most `radius` from the middle.
    CGPoint knob;
    CGFloat radius;
} VWStickPlace;

/// The world as the screen of a phone, a tablet or a computer shows it. Main thread only,
/// unless it says otherwise. Places are in points from the upper left corner.
@interface VWScreenEngine : VWWorldEngine

/// Draws the world into the layer, on a thread of its own, until leave().
- (void)enterWithLayer:(CAMetalLayer*)layer NS_SWIFT_NAME(enter(in:));
/// Returns when nothing is drawn any more.
- (void)leave;
/// While something else covers the world, it goes on without being drawn.
@property BOOL isPaused;

- (void)showSize:(CGSize)size
       safeLeft:(CGFloat)left
          right:(CGFloat)right
            top:(CGFloat)top
         bottom:(CGFloat)bottom NS_SWIFT_NAME(show(size:left:right:top:bottom:));

/// Where the stick is drawn: only a finger that comes down on it walks.
- (void)placeStickAt:(CGPoint)middle NS_SWIFT_NAME(placeStick(at:));

/// A finger, or the button of a mouse. One that asks for options works like a right click.
- (void)finger:(int64_t)finger
        downAt:(CGPoint)spot
asksForOptions:(BOOL)asksForOptions NS_SWIFT_NAME(finger(_:downAt:asksForOptions:));
- (void)finger:(int64_t)finger movedTo:(CGPoint)spot NS_SWIFT_NAME(finger(_:movedTo:));
- (void)fingerUp:(int64_t)finger NS_SWIFT_NAME(fingerUp(_:));

/// Turns the view as a finger would that drags by so much.
- (void)turnRight:(CGFloat)right down:(CGFloat)down NS_SWIFT_NAME(turn(right:down:));
- (void)key:(VWWalkKey)key isDown:(BOOL)isDown NS_SWIFT_NAME(key(_:isDown:));
/// For when the app no longer hears of the keyboard.
- (void)releaseKeys;
- (void)jump;

@property(readonly) VWStickPlace stick;

@end

NS_ASSUME_NONNULL_END
