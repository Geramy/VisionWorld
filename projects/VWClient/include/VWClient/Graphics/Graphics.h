#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// The same as GraphicsKind.
typedef NS_ENUM(NSInteger, VWGraphicsKind) {
    VWGraphicsKindPeople,
    VWGraphicsKindGround,
    VWGraphicsKindSky,
    VWGraphicsKindWater,
    VWGraphicsKindShadows,
    VWGraphicsKindDistance,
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
/// Whether the experimental pure-Loom GPU compute 3D renderer is available on this device.
@property(class, readonly) BOOL loomAvailable;
/// Whether hardware raytracing cores and Loom RT kernels are available on this device.
@property(class, readonly) BOOL loomHardwareRtAvailable;
/// The same for the player in the world, once each time it begins.
+ (nullable NSString*)takeNotice;

@end

NS_ASSUME_NONNULL_END
