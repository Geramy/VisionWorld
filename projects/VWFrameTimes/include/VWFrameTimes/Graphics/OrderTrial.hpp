#pragma once

#include <VWClient/Performance/EyeTargets.hpp>

#import <Metal/Metal.h>

#include <string>

namespace vw::frame_times {

struct OrderTrial {
    static std::string run(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::EyeTargets::Size size,
                           int turns, NSURL* folder);
};

}  // namespace vw::frame_times
