#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWEchoState) {
    VWEchoStateOff,
    /// The system asks the player for the microphone, or it is being switched on.
    VWEchoStateAsking,
    VWEchoStateListening,
    VWEchoStatePlaying,
    VWEchoStateHeard,
    VWEchoStateNothingHeard,
    /// The player did not allow the microphone.
    VWEchoStateRefused,
    VWEchoStateFailed,
};

/// Lets the player say a sentence and hear it once, before they are in the world. See OwnEcho.
/// Main thread only.
@interface VWOwnEcho : NSObject

@property(readonly) VWEchoState state;
/// How far a sign that shows it rises, from 0 to 1.
@property(readonly) float level;

- (void)start;
/// Switches the microphone off and forgets what was said. Call it when the page goes.
- (void)stop;

@end

NS_ASSUME_NONNULL_END
