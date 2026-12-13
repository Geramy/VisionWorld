#pragma once

#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Render/PipelineFactory.hpp>

#import <Metal/Metal.h>

namespace vw::frame_times {

/// Somebody takes their glasses off with the right hand and puts them on again. Fails when the
/// body that the app makes with them, in one mesh, looks different from the body and the glasses
/// drawn one after the other.
class WornCheck {
public:
    enum class Verdict { Good, Different, NoPeople };

    /// `people` is the folder of PeopleShelf.
    WornCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* people, client::EyeTargets::Size size);

    /// Prints a line for each kind of person. With a folder it keeps the pictures there.
    [[nodiscard]] Verdict run(NSURL* pictures) const;

private:
    id<MTLDevice> device_;
    id<MTLCommandQueue> queue_;
    client::PipelineFactory factory_;
    client::EyeTargets targets_;
    NSURL* people_;
    client::EyeTargets::Size size_;
};

}  // namespace vw::frame_times
