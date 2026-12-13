#pragma once

#import <VWClient/Look/FigureDisplay.h>
#import <VWClient/Look/LookState.h>

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// Changes how the player looks. The figure that shows it stands in the world, or before that
/// in a window, from begin to end and follows every change. Main thread only.
@interface VWAvatarEditor : NSObject

/// Whom the player can start from. Empty until begin was successful.
@property(readonly) NSArray<NSString*>* people;
/// Null before that.
@property(readonly, nullable) VWLookState* state;
/// Says who sees what was saved last.
@property(readonly) NSString* reach;

/// Whether the player ever saved a look.
@property(readonly) BOOL hasChosen;

/// Shows the figure in a window. Never while the world is open, which shows it too.
- (VWFigureDisplay*)displayIn:(CAMetalLayer*)layer NS_SWIFT_NAME(display(in:));

/// NO while the people are still being read from the app; ask again soon. Changes that were
/// not saved before the last end are still there.
- (BOOL)begin;
- (void)end;

- (void)choosePerson:(NSString*)person NS_SWIFT_NAME(choose(person:));
- (void)chooseClothes:(uint32_t)number NS_SWIFT_NAME(choose(clothes:));
- (void)chooseColor:(uint32_t)color part:(NSInteger)part NS_SWIFT_NAME(choose(color:part:));
/// All that happens while `isDragging` is one step to undo.
- (void)slide:(NSInteger)number
           to:(float)amount
    isDragging:(BOOL)isDragging NS_SWIFT_NAME(slide(_:to:isDragging:));
/// Anybody, in colors that suit them.
- (void)surprise;

- (void)undo;
/// The same person as they came.
- (void)reset;
/// Back to what was saved last.
- (void)cancel;
- (void)save;

/// Turns the figure, in radians. The side that the player sees goes to the right.
- (void)turnBy:(float)angle NS_SWIFT_NAME(turn(by:));

/// Whether the player sees the hands of their avatar as their own, so that the real ones
/// need not be seen.
@property(readonly) BOOL wearsHands;

@end

NS_ASSUME_NONNULL_END
