#pragma once

#import <Metal/Metal.h>

namespace vw::frame_times {

/// Whether somebody looks the same after their model went and came back, while others were drawn all
/// the time. With and without a skin that they painted. Run it with the sanitizers, too.
class LeaveCheck {
public:
    enum class Verdict { Good, Bad, NoPeople };

    /// `people` is what PeopleShelf wants.
    LeaveCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* people)
        : device_(device), library_(library), people_(people) {}

    [[nodiscard]] Verdict run() const;

private:
    id<MTLDevice> device_;
    id<MTLLibrary> library_;
    NSURL* people_;
};

}  // namespace vw::frame_times
