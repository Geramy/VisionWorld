#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// Finds out whether the video of the wearer's Persona is good enough to start an avatar
/// from: how many pictures come, and whether a face is found in them. Only numbers go into
/// the start-up log. No picture outlives the moment in which it is looked at.
@interface PersonaProbe : NSObject

/// Asks for the camera if nobody has yet. `done` gets NO when the wearer declines or when
/// there is no such camera, as in the simulator.
- (void)start:(void (^)(BOOL isRunning))done NS_SWIFT_ASYNC_NAME(start());
- (void)stop;

/// Writes down what came since the last report. `moment` says what the app was doing.
- (void)reportDuring:(NSString*)moment NS_SWIFT_NAME(report(during:));

@end

NS_ASSUME_NONNULL_END
