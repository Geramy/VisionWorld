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
/// For a square of land, which is painted in place of the name. Otherwise 0.
@property(readonly) NSInteger squareMetresWide;
@end

/// What can be done with a thing in the world, as it is painted. The sizes are in points;
/// the gap is above the note and above each row.
@interface VWOptionPage : NSObject
@property(readonly) uint32_t number;
/// In English, or a name.
@property(readonly) NSString* title;
/// Empty where it has no name.
@property(readonly) NSString* city;
@property(readonly) float metresAway;
/// In English. Nothing is painted for an empty one.
@property(readonly) NSString* note;
@property(readonly) NSArray<VWOptionRow*>* rows;

@property(class, readonly) CGFloat width;
@property(class, readonly) CGFloat titleHeight;
@property(class, readonly) CGFloat noteHeight;
@property(class, readonly) CGFloat rowHeight;
@property(class, readonly) CGFloat gap;
@end

NS_ASSUME_NONNULL_END
