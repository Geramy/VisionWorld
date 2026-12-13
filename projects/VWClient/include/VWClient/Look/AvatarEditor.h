#pragma once

#import <VWClient/Look/FigureDisplay.h>

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// The colors that one part of the player can have, each as 0xRRGGBB.
@interface VWColorChoice : NSObject
/// Which part it is, for chooseColor.
@property(readonly) NSInteger part;
@property(readonly) NSString* title;
@property(readonly) NSArray<NSNumber*>* colors;
@property(readonly) NSNumber* chosen;
/// Or of the body.
@property(readonly) BOOL isOfClothes;
@end

/// Whole clothes that the player can put on.
@interface VWClothesChoice : NSObject
/// For chooseClothes.
@property(readonly) uint32_t number;
@property(readonly) NSString* title;
@property(readonly) BOOL areWorn;
@end

/// One thing about the body or face that goes from one end to another.
@interface VWLookSlider : NSObject
/// Which one it is, for slide.
@property(readonly) NSInteger number;
@property(readonly) NSString* title;
/// What its ends are like.
@property(readonly) NSString* low;
@property(readonly) NSString* high;
/// -1, or 0 when it only goes one way. The other end is 1.
@property(readonly) float lowest;
/// 0 is as the person came.
@property(readonly) float amount;
@end

@interface VWSliderGroup : NSObject
@property(readonly) NSString* title;
/// Or of the rest of the body.
@property(readonly) BOOL isOfFace;
@property(readonly) NSArray<VWLookSlider*>* sliders;
@end

/// How the player looks on the page at this moment.
@interface VWLookState : NSObject
/// One of the people of the editor.
@property(readonly) NSString* person;
@property(readonly) NSArray<VWColorChoice*>* choices;
/// Empty for a person who only has their own.
@property(readonly) NSArray<VWClothesChoice*>* clothes;
/// Empty for a person whose body nobody can change yet.
@property(readonly) NSArray<VWSliderGroup*>* sliderGroups;
@property(readonly) BOOL canUndo;
/// Whether there is something to save.
@property(readonly) BOOL isChanged;
@end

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
