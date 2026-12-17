#import <VWClient/Graphics/Graphics.h>

#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClient/Graphics/LatePictures.hpp>

using vw::client::GraphicsChoice;
using vw::client::GraphicsKind;
using vw::client::GraphicsSettings;
using vw::client::GraphicsStep;
using vw::client::LatePictures;

static_assert(static_cast<int>(GraphicsKind::Ground) == VWGraphicsKindGround &&
              static_cast<int>(GraphicsKind::Distance) == VWGraphicsKindDistance &&
              vw::client::kGraphicsKinds == VWGraphicsKindDistance + 1);

@implementation VWGraphics

+ (NSString*)settingOf:(VWGraphicsKind)kind {
    return @(GraphicsSettings::name_of(static_cast<GraphicsKind>(kind)));
}

+ (NSInteger)usualStepOf:(VWGraphicsKind)kind {
    return static_cast<NSInteger>(GraphicsSettings::usual().step(static_cast<GraphicsKind>(kind)));
}

+ (NSInteger)finestStepOf:(VWGraphicsKind)kind {
    return static_cast<NSInteger>(GraphicsChoice::finest(static_cast<GraphicsKind>(kind)));
}

+ (void)goOneStepLower {
    const auto now = GraphicsSettings::now();
    const auto lower = now.one_step_lower(GraphicsSettings::usual());
    for (NSInteger kind = 0; kind <= VWGraphicsKindDistance; ++kind) {
        [NSUserDefaults.standardUserDefaults setInteger:static_cast<NSInteger>(lower.step(static_cast<GraphicsKind>(kind)))
                                                 forKey:[self settingOf:static_cast<VWGraphicsKind>(kind)]];
    }
}

+ (BOOL)picturesComeLate {
    return LatePictures::come();
}

+ (BOOL)loomAvailable {
    return !GraphicsSettings::loom_kernel_folder().empty();
}

+ (BOOL)loomHardwareRtAvailable {
    return GraphicsSettings::loom_hardware_rt_available();
}

+ (BOOL)metalRtAvailable {
    return GraphicsSettings::metal_rt_available();
}

+ (nullable NSString*)takeNotice {
    return LatePictures::take_news() ? @"Pictures come late. Choose less in the settings under Graphics." : nil;
}

@end
