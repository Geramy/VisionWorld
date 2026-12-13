#pragma once

#include <VWClient/Render/PeopleShelf.hpp>
#include <VWClient/Render/PersonSkin.hpp>
#include <VWClientCore/Look/Fitting.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Ids.hpp>

#import <Metal/Metal.h>

#include <cstdint>
#include <map>
#include <memory>

namespace vw::client {

/// Makes the skins of people who painted one, on another thread. One thread asks.
class SkinWorkshop {
public:
    /// `folder` holds what tools/avatar/pack_people.py wrote.
    SkinWorkshop(id<MTLDevice> device, id<MTLLibrary> shaders, const PeopleShelf& shelf, NSURL* folder);

    /// Before the first skin_of() of a frame. Skins for the models of another shelf are made anew.
    void follow(const PeopleShelf& shelf);

    /// Ask for everybody who is drawn, in each frame, once the shelf has people. Null for those
    /// who painted none, and until the first one is finished. While it changes, the last one that
    /// is finished.
    [[nodiscard]] std::shared_ptr<const PersonSkin> skin_of(PlayerId player,
                                                            const std::shared_ptr<const avatar::AvatarLook>& look);

    /// Forgets those who were not asked for since the last call.
    void end_frame();

private:
    using Look = std::shared_ptr<const avatar::AvatarLook>;
    struct Wearer {
        std::shared_ptr<Fitting<PersonSkin>> fitting = std::make_shared<Fitting<PersonSkin>>();
        /// Whose skin was asked for last, and what counts of it.
        Look look;
        Look recipe;
        std::uint64_t seen_in = 0;
    };

    PeopleShelf shelf_;
    /// Makes the tailor when the first skin is wanted, on the thread that needs it.
    struct Table;
    std::shared_ptr<Table> table_;
    dispatch_queue_t queue_;
    std::map<PlayerId, Wearer> wearers_;
    std::uint64_t frame_ = 0;
};

}  // namespace vw::client
