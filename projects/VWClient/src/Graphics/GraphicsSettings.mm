#include <VWClient/Graphics/GraphicsSettings.hpp>

#include <VWClient/App/WatchedSetting.hpp>

#import <Foundation/Foundation.h>
#import <TargetConditionals.h>

namespace vw::client {
namespace {

/// In the order of GraphicsKind.
constexpr std::array<const char*, kGraphicsKinds> kNames{"GraphicsPeople",  "GraphicsThings",   "GraphicsGround",
                                                         "GraphicsSky",     "GraphicsWater",    "GraphicsShadows",
                                                         "GraphicsDistance", "GraphicsSharpness"};

GraphicsChoice read() {
    auto choice = GraphicsSettings::usual();
    NSUserDefaults* settings = NSUserDefaults.standardUserDefaults;
    if (![settings boolForKey:@"GraphicsOwn"]) {
        return choice;
    }
    for (std::size_t kind = 0; kind < kNames.size(); ++kind) {
        NSString* name = @(kNames[kind]);
        if ([settings objectForKey:name] != nil) {
            const auto step = std::clamp<NSInteger>([settings integerForKey:name], 0, 3);
            choice = choice.with(static_cast<GraphicsKind>(kind), static_cast<GraphicsStep>(step));
        }
    }
    return choice;
}

}  // namespace

GraphicsChoice GraphicsSettings::usual() {
#if TARGET_OS_OSX
    return GraphicsChoice::for_mac();
#else
    return {};
#endif
}

GraphicsChoice GraphicsSettings::now() {
    return WatchedSetting::now<[] { return read(); }>();
}

const char* GraphicsSettings::name_of(GraphicsKind kind) {
    return kNames[static_cast<std::size_t>(kind)];
}

bool GraphicsSettings::is_own() {
    return WatchedSetting::now<[]() -> bool { return [NSUserDefaults.standardUserDefaults boolForKey:@"GraphicsOwn"]; }>();
}

}  // namespace vw::client
