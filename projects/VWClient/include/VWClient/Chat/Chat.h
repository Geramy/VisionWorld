#pragma once

#import <Foundation/Foundation.h>

#import <VWClient/Friends/Friends.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWAudienceKind) {
    VWAudienceKindNearby,
    VWAudienceKindFriend,
    VWAudienceKindGroup,
};

/// Whom a conversation is with. `number` is the person or the group.
typedef struct {
    VWAudienceKind kind;
    uint64_t number;
} VWAudience;

/// The numbers are those of chat::ReportReason.
typedef NS_ENUM(NSInteger, VWReportReason) {
    VWReportReasonInsults = 1,
    VWReportReasonThreats = 2,
    VWReportReasonSexual = 3,
    VWReportReasonChildren = 4,
    VWReportReasonAdvertising = 5,
    VWReportReasonOther = 6,
    VWReportReasonName = 7,
    VWReportReasonBehaviour = 8,
};

/// One message of a conversation.
@interface VWChatLine : NSObject
/// Different for each line, and grows.
@property(readonly) uint64_t number;
/// 0 for the player's own.
@property(readonly) VWPersonNumber from;
@property(readonly) NSString* name;
@property(readonly) NSString* text;
/// Set when there are rude words in it: the text without them.
@property(readonly, nullable) NSString* coveredText;
/// Nothing until the server has taken it.
@property(readonly, nullable) NSDate* sentAt;
/// Why nobody read it.
@property(readonly, nullable) NSString* problem;
@end

typedef uint64_t VWThingNumber;

/// The conversations of the player. They are in memory only. Any thread may use it.
@interface VWChat : NSObject

/// Oldest first, without muted people.
- (NSArray<VWChatLine*>*)linesWith:(VWAudience)audience NS_SWIFT_NAME(lines(with:));
/// NO when there is nothing in the text that can be sent, or too much.
- (BOOL)write:(NSString*)text to:(VWAudience)audience NS_SWIFT_NAME(write(_:to:));

/// Calls `action`, on the main thread, when the player wants to write to a friend they look
/// at. Set it before the world opens.
- (void)onTurningTo:(void (^)(VWPersonNumber))action NS_SWIFT_NAME(onTurning(_:));

/// Calls `action`, on the main thread, when the player wants to report someone
/// they look at, or the owner of a thing for that. Set it before the world opens.
- (void)onReporting:(void (^)(VWPersonNumber, NSString* name, VWThingNumber))action NS_SWIFT_NAME(onReporting(_:));

/// Messages to the player that they have not read. What was said nearby does not count.
@property(readonly) NSInteger unread;
- (NSInteger)unreadWith:(VWAudience)audience NS_SWIFT_NAME(unread(with:));
/// The player sees the conversation now.
- (void)readWith:(VWAudience)audience NS_SWIFT_NAME(read(with:));

/// The messages that would go along with a report, oldest first.
- (NSArray<NSString*>*)evidenceAbout:(VWPersonNumber)person with:(VWAudience)audience
    NS_SWIFT_NAME(evidence(about:with:));
- (void)report:(VWPersonNumber)person
          with:(VWAudience)audience
        reason:(VWReportReason)reason NS_SWIFT_NAME(report(_:with:reason:));
- (void)reportThing:(VWThingNumber)thing
                 of:(VWPersonNumber)owner
             reason:(VWReportReason)reason NS_SWIFT_NAME(report(thing:of:reason:));
/// What the server said to the last report, once.
- (nullable NSString*)takeReportAnswer;

/// Whether rude words are covered, in the conversations and above heads. They are unless the
/// player, who is an adult, chose otherwise on this headset.
@property BOOL coversRudeWords;

/// Muted people stay out of sight, on this headset and until the player changes it.
/// Nobody is told.
- (BOOL)isMuted:(VWPersonNumber)person;
- (void)mute:(VWPersonNumber)person isOn:(BOOL)isOn NS_SWIFT_NAME(mute(_:_:));

/// All conversations, and who is muted.
- (void)forgetEverything;

@end

NS_ASSUME_NONNULL_END
