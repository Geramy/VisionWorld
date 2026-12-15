#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(uint32_t, VWLemonExpression) {
    VWLemonExpressionIdle, VWLemonExpressionListening, VWLemonExpressionWaiting,
    VWLemonExpressionSpeaking, VWLemonExpressionOpening,
    VWLemonExpressionTranscribing, VWLemonExpressionPreparingVoice
};

/// What the player can press that has to do with voices.
@interface VWVoiceButtons : NSObject

/// Switches the microphone on and off, like the button in the view.
- (void)pressMicrophone;

/// Main thread. Only a bot marked as ours by the server can start a private session.
@property(readonly) uint64_t ownBot;
- (uint64_t)takeRequestedBot;
- (uint64_t)takeFreshBot;
- (BOOL)takeDevelopmentMessageDismissal;
- (void)setDevelopmentMessageShown:(BOOL)shown;
- (BOOL)beginPrivateTurn:(uint64_t)bot;
@property(readonly) BOOL privateMicReady;
@property(readonly) BOOL privateMicFailed;
- (void)pausePrivateTurn;
- (void)showLemonExpression:(VWLemonExpression)expression bot:(uint64_t)bot NS_SWIFT_NAME(showLemonExpression(_:bot:));
- (void)endPrivateConversation;
/// A complete utterance in mono PCM WAV format, once, kept only in memory.
- (nullable NSData*)takeUtterance;

/// What to tell the player about voices, once.
- (nullable NSString*)takeNotice;

/// Whether players can try out voices: see VoiceDesk. Development builds only.
@property(class, readonly) BOOL offersTrial;

/// The figure appears before the player as soon as they are in the world.
- (void)pressTrial;

@end

NS_ASSUME_NONNULL_END
