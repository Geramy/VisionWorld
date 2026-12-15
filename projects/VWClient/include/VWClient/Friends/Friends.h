#pragma once

#import <Foundation/Foundation.h>

@class VWGroups;

NS_ASSUME_NONNULL_BEGIN

/// A person, as the server names them.
typedef uint64_t VWPersonNumber;

typedef NS_ENUM(NSInteger, VWFriendState) {
    VWFriendStateFriends,
    VWFriendStateTheyAsked,
    VWFriendStateYouAsked,
};

/// What a friend may know. Each step includes the one before.
typedef NS_ENUM(NSInteger, VWOpenness) {
    /// The same as for all friends.
    VWOpennessAsForAll = -1,
    VWOpennessNothing = 0,
    VWOpennessCity = 1,
    VWOpennessVisits = 2,
};

/// Someone the player has to do with.
@interface VWFriend : NSObject
@property(readonly) VWPersonNumber person;
@property(readonly) NSString* name;
@property(readonly) VWFriendState state;
/// What the player lets them know.
@property(readonly) VWOpenness openness;
@property(readonly) BOOL isHere;
/// Where they are, as far as they let the player know.
@property(readonly) NSString* whereabouts;
/// Whether the player may come to them now.
@property(readonly) BOOL canBeVisited;
@end

/// All that has to do with friends, as it is at this moment. Any thread may use it.
@interface VWFriends : NSObject

/// Whether the server does not know who the player is, so they can have no friends.
@property(readonly) BOOL isGuest;
@property(readonly) VWPersonNumber ownPerson;
/// Friends, and those who asked or were asked.
@property(readonly) NSArray<VWFriend*>* everyone;
/// The groups the player is in or was invited to.
@property(readonly) VWGroups* groups;
/// Only their names and numbers are filled in.
@property(readonly) NSArray<VWFriend*>* blocked;
/// What friends without a setting of their own may know.
@property(readonly) VWOpenness openness;

/// Asks to be friends, or agrees.
- (void)ask:(VWPersonNumber)person;
/// Ends a friendship, turns down a request or takes one back.
- (void)end:(VWPersonNumber)person;
- (void)block:(VWPersonNumber)person name:(NSString*)name;
- (void)unblock:(VWPersonNumber)person;
- (void)open:(VWOpenness)openness toFriend:(VWPersonNumber)person NS_SWIFT_NAME(open(_:to:));
- (void)openToAll:(VWOpenness)openness;

/// Stands next to a friend who lets the player come.
- (void)goTo:(VWPersonNumber)person NS_SWIFT_NAME(go(to:));

/// Has the server forget the player and all that is theirs. Their land goes to `heir`, a
/// friend, or with 0 to nobody.
- (void)removeMeAndGiveLandTo:(VWPersonNumber)heir NS_SWIFT_NAME(removeMe(givingLandTo:));
/// The server has done so, and the app is removing the keys.
@property(readonly) BOOL isBeingRemoved;
/// Whether all that is done. The app then has to leave.
@property(readonly) BOOL isRemoved;
/// The Nexus network still knows this device.
@property(readonly) BOOL isDeviceLeft;
/// Whether that will be so after a removal.
@property(class, readonly) BOOL leavesDevice;

/// Why the server did not do what the player last wanted, once.
- (nullable NSString*)takeProblem;

@end

NS_ASSUME_NONNULL_END
