#pragma once

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// One thing that the player can do, as it is painted.
@interface VWOptionRow : NSObject
/// In English.
@property(readonly) NSString* name;
/// The name of an SF Symbol.
@property(readonly) NSString* symbol;
@end

/// What can be done with a thing in the world, as it is painted. The sizes are in points;
/// the gap is above each row.
@interface VWOptionPage : NSObject
@property(readonly) uint32_t number;
/// In English, or a name.
@property(readonly) NSString* title;
/// Empty where it has no name.
@property(readonly) NSString* city;
@property(readonly) float metresAway;
@property(readonly) NSArray<VWOptionRow*>* rows;

@property(class, readonly) CGFloat width;
@property(class, readonly) CGFloat titleHeight;
@property(class, readonly) CGFloat rowHeight;
@property(class, readonly) CGFloat gap;
@end

NS_ASSUME_NONNULL_END
