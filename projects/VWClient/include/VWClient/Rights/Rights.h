#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// Who may come to land, beside its owner and those with a right of their own.
typedef NS_ENUM(NSInteger, VWVisitors) {
    VWVisitorsEveryone,
    VWVisitorsFriends,
    VWVisitorsNobody,
};

/// A person or a group with a right of their own on land, or who may get one.
@interface VWRightHolder : NSObject
/// Different for each of them.
@property(readonly) NSString* key;
@property(readonly) NSString* name;
@property(readonly) BOOL isGroup;
@property(readonly) BOOL mayCome;
/// Whether they decide who may do what there, like the player.
@property(readonly) BOOL mayDecide;
@end

/// Who may do what on the land that the player chose in the world last, as it is at this
/// moment. Any thread may use it.
@interface VWRights : NSObject

/// NO until the server has said how it is.
@property(readonly) BOOL isKnown;
@property(readonly) NSString* city;
/// Groups have no friends, so nobody can let only those come.
@property(readonly) BOOL isOfGroup;
/// Otherwise the player only manages it, and "friends" are those of its owner.
@property(readonly) BOOL isOwn;
@property(readonly) VWVisitors visitors;
@property(readonly) NSArray<VWRightHolder*>* holders;
/// Friends and groups of the player without a right of their own there.
@property(readonly) NSArray<VWRightHolder*>* candidates;

- (void)letIn:(VWVisitors)visitors NS_SWIFT_NAME(letIn(_:));
/// Also gives a candidate their first right. Without any right they are candidates again.
- (void)change:(VWRightHolder*)holder
       mayCome:(BOOL)mayCome
     mayDecide:(BOOL)mayDecide NS_SWIFT_NAME(change(_:mayCome:mayDecide:));
- (void)remove:(VWRightHolder*)holder;

/// Why the server did not do what the player last wanted here, once.
- (nullable NSString*)takeProblem;

@end

NS_ASSUME_NONNULL_END
