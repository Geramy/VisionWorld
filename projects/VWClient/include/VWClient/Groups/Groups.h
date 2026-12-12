#pragma once

#import <Foundation/Foundation.h>

#import <VWClient/Friends/Friends.h>

NS_ASSUME_NONNULL_BEGIN

/// A group that the player is in or invited to.
@interface VWGroup : NSObject
@property(readonly) uint64_t number;
@property(readonly) NSString* name;
/// They have not joined yet.
@property(readonly) BOOL isInvitation;
/// Whether the player runs it. Then they can ask others to join, or end it.
@property(readonly) BOOL isHead;
@end

/// The player's groups, as they are at this moment. Any thread may use it. Problems come
/// through -[VWFriends takeProblem].
@interface VWGroups : NSObject

@property(readonly) NSArray<VWGroup*>* all;

- (void)found:(NSString*)name;
- (void)invite:(VWPersonNumber)person to:(uint64_t)group NS_SWIFT_NAME(invite(_:to:));
- (void)join:(uint64_t)group;
/// Leaves a group, or turns down an invitation.
- (void)leave:(uint64_t)group;
- (void)end:(uint64_t)group;

@end

NS_ASSUME_NONNULL_END
