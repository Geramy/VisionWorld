#pragma once

#include <VWClient/Render/PersonBody.hpp>
#include <VWClientCore/Look/Fitting.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Ids.hpp>

#import <Metal/Metal.h>

#include <cstdint>
#include <map>
#include <memory>

namespace vw::client {

/// Makes the bodies of people who changed theirs, on other threads. One thread asks.
class BodyWorkshop {
public:
    /// `folder` holds what tools/avatar/pack_people.py wrote.
    BodyWorkshop(id<MTLDevice> device, NSURL* folder);

    /// Ask for everybody who is drawn, in each frame. Null for those who need no body of
    /// their own, and until the first one is finished. While the look changes, the last
    /// one that is finished.
    [[nodiscard]] std::shared_ptr<const PersonBody> body_of(PlayerId player,
                                                            const std::shared_ptr<const avatar::AvatarLook>& look);

    /// Forgets those who were not asked for since the last call.
    void end_frame();

private:
    /// What bodies are made from. The threads that make them share it.
    class Patterns;
    struct Wearer {
        std::shared_ptr<Fitting<PersonBody>> fitting = std::make_shared<Fitting<PersonBody>>();
        std::uint64_t seen_in = 0;
    };

    std::shared_ptr<Patterns> patterns_;
    /// The player waits for their own body, so it does not stand in line with the others.
    dispatch_queue_t own_queue_;
    dispatch_queue_t queue_;
    std::map<PlayerId, Wearer> wearers_;
    std::uint64_t frame_ = 0;
};

}  // namespace vw::client
