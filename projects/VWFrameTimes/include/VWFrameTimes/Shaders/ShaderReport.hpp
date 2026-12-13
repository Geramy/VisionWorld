#pragma once

#include <VWClient/Performance/EyeTargets.hpp>

#import <Metal/Metal.h>

#include <string>

namespace vw::frame_times {

/// What every shader costs in the pictures that players see most.
class ShaderReport {
public:
    ShaderReport(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::EyeTargets::Size size);

    /// A line for each shader in each view, with commas between. `only` is the name of one view, or empty.
    /// With `is_whole` only a line for each view, which is quick.
    [[nodiscard]] std::string run(int turns, const std::string& only, bool is_whole) const;
    /// Counts of instructions, registers and reads of each shader; see ShaderFacts.
    [[nodiscard]] std::string facts() const;

private:
    id<MTLDevice> device_;
    id<MTLLibrary> library_;
    NSURL* resources_;
    client::EyeTargets::Size size_;
};

}  // namespace vw::frame_times
