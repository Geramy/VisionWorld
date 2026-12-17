#include <VWClient/Graphics/GraphicsSettings.hpp>

#include <VWClient/App/WatchedSetting.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <TargetConditionals.h>

namespace vw::client {
namespace {

/// In the order of GraphicsKind.
constexpr std::array<const char*, kGraphicsKinds> kNames{"GraphicsPeople", "GraphicsGround",  "GraphicsSky",
                                                         "GraphicsWater",  "GraphicsShadows", "GraphicsDistance"};

GraphicsChoice read() {
    auto choice = GraphicsSettings::usual();
    NSUserDefaults* settings = NSUserDefaults.standardUserDefaults;
    if (![settings boolForKey:@"GraphicsOwn"]) {
        return choice;
    }
    for (std::size_t kind = 0; kind < kNames.size(); ++kind) {
        NSString* name = @(kNames[kind]);
        if ([settings objectForKey:name] != nil) {
            const auto step = std::clamp<NSInteger>([settings integerForKey:name], 0, 2);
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

std::string GraphicsSettings::loom_kernel_folder() {
    static const std::string cached = []() -> std::string {
        id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
        if (dev == nil || ![dev supportsFamily:MTLGPUFamilyApple10]) {
            return {};
        }
        NSFileManager* fm = NSFileManager.defaultManager;
        NSString* file = @"LoomWorldTrace.apple10.metallib";
        NSMutableArray<NSString*>* dirs = [NSMutableArray array];
        if (NSString* res = NSBundle.mainBundle.resourcePath) {
            [dirs addObject:res];
            [dirs addObject:[res stringByAppendingPathComponent:@"kernels/render"]];
        }
        [dirs addObject:[fm.currentDirectoryPath stringByAppendingPathComponent:@"build/kernels/render"]];
        for (NSString* dir in dirs) {
            if ([fm fileExistsAtPath:[dir stringByAppendingPathComponent:file]]) {
                return std::string{dir.UTF8String};
            }
        }
        return {};
    }();
    return cached;
}

bool GraphicsSettings::use_loom_renderer() {
    if (loom_kernel_folder().empty()) {
        return false;
    }
    return WatchedSetting::now<[]() -> bool {
        NSString* val = [NSUserDefaults.standardUserDefaults stringForKey:@"RendererBackend"];
        return val == nil || [val caseInsensitiveCompare:@"loom"] == NSOrderedSame;
    }>();
}

bool GraphicsSettings::metal_rt_available() {
    static const bool cached = []() -> bool {
        id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
        return dev != nil && dev.supportsRaytracing && [dev supportsFamily:MTLGPUFamilyApple9];
    }();
    return cached;
}

bool GraphicsSettings::use_metal_rt_renderer() {
    if (!metal_rt_available()) {
        return false;
    }
    return WatchedSetting::now<[]() -> bool {
        NSString* val = [NSUserDefaults.standardUserDefaults stringForKey:@"RendererBackend"];
        if (val == nil || [val caseInsensitiveCompare:@"loom"] == NSOrderedSame) {
            return loom_kernel_folder().empty();
        }
        return [val caseInsensitiveCompare:@"metal_rt"] == NSOrderedSame;
    }>();
}

bool GraphicsSettings::loom_compact_bvh() {
    return WatchedSetting::now<[]() -> bool {
        return [NSUserDefaults.standardUserDefaults boolForKey:@"LoomCompactBvh"];
    }>();
}

bool GraphicsSettings::loom_hardware_rt_available() {
    static const bool cached = []() -> bool {
        const auto folder = loom_kernel_folder();
        if (folder.empty()) { return false; }
        id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
        if (dev == nil || !dev.supportsRaytracing || ![dev supportsFamily:MTLGPUFamilyApple9]) {
            return false;
        }
        NSString* path = [@(folder.c_str()) stringByAppendingPathComponent:@"LoomEdgeResolveRt.apple10.metallib"];
        return [NSFileManager.defaultManager fileExistsAtPath:path];
    }();
    return cached;
}

bool GraphicsSettings::loom_hardware_rt() {
    if (!loom_hardware_rt_available()) {
        return false;
    }
    return WatchedSetting::now<[]() -> bool {
        NSUserDefaults* defs = NSUserDefaults.standardUserDefaults;
        return [defs objectForKey:@"LoomHardwareRt"] == nil ? true : [defs boolForKey:@"LoomHardwareRt"];
    }>();
}

}  // namespace vw::client
