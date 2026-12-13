#pragma once

#import <VWClient/Menu/WindowKeeping.h>

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <simd/simd.h>

NS_ASSUME_NONNULL_BEGIN

/// A round button in the row.
@interface VWGrownButton : NSObject

@property(readonly) NSString* symbol;
/// What it opens; "" is the menu's first page.
@property(readonly) NSString* page;
@property(readonly) NSInteger count;
/// Its middle, to the right and down from that of the row, in metres for a row that hangs a
/// metre away.
@property(readonly) CGPoint place;

@end

/// Trial: the row of buttons as the system shows it, which may let them grow while the player
/// looks at them. It shows them in a volume that stands still in the room, so the app moves
/// them inside it. Outside of it the app draws its own. Main thread only.
@interface VWGrownRow : NSObject

- (instancetype)init NS_UNAVAILABLE;

/// Not in builds for players.
@property(class, readonly) BOOL isOffered;

/// How many times as large the row is while the player looks at it.
@property(class, readonly) CGFloat growth;

/// What to do about the volume. Ask a few times a second.
- (VWWindowStep)nextInWorld:(BOOL)isInWorld hasVolume:(BOOL)hasVolume now:(NSTimeInterval)now;

/// Call once a frame while the volume is there. NO while the row must not be seen.
- (BOOL)hangInVolume:(simd_float4x4)volumeFromRoom
            halfSize:(simd_float3)halfSize NS_SWIFT_NAME(hang(volumeFromRoom:halfSize:));

/// Where it hangs in the volume. It faces the player, and is as much smaller as it is nearer
/// than a metre.
@property(readonly) simd_float4x4 place;
/// Another array only when something has changed.
@property(readonly) NSArray<VWGrownButton*>* buttons;

@end

NS_ASSUME_NONNULL_END
