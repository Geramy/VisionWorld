#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// Lets the player try out voices on their headset: see VoiceDesk. Development builds only.
@interface VWVoiceTrialButton : NSObject

@property(class, readonly) BOOL isOffered;

/// The figure appears before the player as soon as they are in the world.
- (void)press;

@end

NS_ASSUME_NONNULL_END
