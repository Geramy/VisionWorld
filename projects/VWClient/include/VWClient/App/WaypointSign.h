#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWWaypointKind) {
    VWWaypointKindLand,
    VWWaypointKindCity,
    VWWaypointKindGroup,
    VWWaypointKindFriend,
    VWWaypointKindStart,
    VWWaypointKindMarked,
};

/// A place in the world that a sign points to.
@interface VWWaypointPlace : NSObject
@property(readonly) VWWaypointKind kind;
/// In English, or chosen by someone.
@property(readonly) NSString* name;
/// It lies somewhere in this city. Empty for one that is known exactly.
@property(readonly) NSString* city;
@property(readonly) float metresAway;
@end

/// What the sign of a waypoint says. Its ground is drawn with the world, so only the rest is painted.
@interface VWWaypointSign : NSObject
@property(readonly) NSArray<VWWaypointPlace*>* places;
/// How many more it stands for.
@property(readonly) NSInteger others;
/// The name of an SF Symbol that shows where to turn. Nil when the place is in sight.
@property(readonly, nullable) NSString* arrow;

/// The height of each place, in points.
@property(class, readonly) CGFloat lineHeight;
@property(class, readonly) CGFloat pixelsPerPoint;
@end

NS_ASSUME_NONNULL_END
