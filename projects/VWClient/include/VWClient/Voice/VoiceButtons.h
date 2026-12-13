#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// What the player can press that has to do with voices.
@interface VWVoiceButtons : NSObject

/// Switches the microphone on and off, like the button in the view.
- (void)pressMicrophone;

/// What to tell the player about voices, once.
- (nullable NSString*)takeNotice;

/// Whether players can try out voices: see VoiceDesk. Development builds only.
@property(class, readonly) BOOL offersTrial;

/// The figure appears before the player as soon as they are in the world.
- (void)pressTrial;

@end

NS_ASSUME_NONNULL_END
