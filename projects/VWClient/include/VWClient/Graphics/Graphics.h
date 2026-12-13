#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// The same as GraphicsKind.
typedef NS_ENUM(NSInteger, VWGraphicsKind) {
    VWGraphicsKindPeople,
    VWGraphicsKindThings,
    VWGraphicsKindGround,
    VWGraphicsKindSky,
    VWGraphicsKindWater,
    VWGraphicsKindShadows,
    VWGraphicsKindDistance,
    VWGraphicsKindSharpness,
};

/// What the page Graphics needs to know, and what else is not C++. See GraphicsSettings.
@interface VWGraphics : NSObject

/// The setting that holds the step of a kind.
+ (NSString*)settingOf:(VWGraphicsKind)kind NS_SWIFT_NAME(setting(of:));
/// The step that this device starts with, and the finest there is.
+ (NSInteger)usualStepOf:(VWGraphicsKind)kind NS_SWIFT_NAME(usualStep(of:));
+ (NSInteger)finestStepOf:(VWGraphicsKind)kind NS_SWIFT_NAME(finestStep(of:));
/// Makes every kind one step plainer that is finer than usual, or all of them when none is.
+ (void)goOneStepLower;

/// Whether this device cannot keep up with what the player chose.
@property(class, readonly) BOOL picturesComeLate;
/// The same for the player in the world, once each time it begins.
+ (nullable NSString*)takeNotice;

/// How many pixels a screen is drawn with along each side, for each that it has.
@property(class, readonly) CGFloat screenScale;
/// How sharp a headset has to be able to draw, from what it does by itself. Call it before the
/// world opens: the sharpness can change later, but not go above this.
+ (float)layerQualityFromUsual:(float)usual NS_SWIFT_NAME(layerQuality(usual:));

@end

NS_ASSUME_NONNULL_END
