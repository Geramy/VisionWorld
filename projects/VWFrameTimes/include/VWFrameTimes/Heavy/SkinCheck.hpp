#pragma once

#import <Metal/Metal.h>

namespace vw::frame_times {

/// Whether people get the skins that they painted, also when the picture that asked for them is
/// done long before a skin is fitted.
class SkinCheck {
public:
    enum class Verdict { Good, Bad, NoPeople };

    /// `people` is what PeopleShelf wants.
    SkinCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* people)
        : device_(device), library_(library), people_(people) {}

    [[nodiscard]] Verdict run() const;

private:
    id<MTLDevice> device_;
    id<MTLLibrary> library_;
    NSURL* people_;
};

}  // namespace vw::frame_times
