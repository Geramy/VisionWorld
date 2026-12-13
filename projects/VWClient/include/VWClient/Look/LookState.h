#pragma once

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
/// Instead of the one that the person came with.
@property(readonly) BOOL wearsPaintedSkin;
@property(readonly) BOOL canUndo;
/// Whether there is something to save.
@property(readonly) BOOL isChanged;
@end

NS_ASSUME_NONNULL_END
