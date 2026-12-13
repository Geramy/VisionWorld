#pragma once

#include <VWClient/Models/ImportedSkins.hpp>
#include <VWClient/Render/PeopleShelf.hpp>
#include <VWClient/Render/PersonSkin.hpp>
#include <VWClientCore/Look/Fitting.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>

#import <Metal/Metal.h>

#include <atomic>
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
    /// who painted none, and until the first one is there and finished. While it changes, the last
    /// one that is finished. `others` has what this player did not paint. It may be null.
    [[nodiscard]] std::shared_ptr<const PersonSkin> skin_of(PlayerId player,
                                                            const std::shared_ptr<const avatar::AvatarLook>& look,
                                                            const std::shared_ptr<ImportedSkins>& others);

    /// Forgets those who were not asked for since the last call.
    void end_frame();

private:
    using Look = std::shared_ptr<const avatar::AvatarLook>;
    /// For the files of a skin, which may have to come from the world.
    struct Search {
        explicit Search(const Sha256::Digest& wanted) : skin(wanted) {}

        const Sha256::Digest skin;
        std::atomic<bool> is_over = false;
        TimePoint next_look{};
    };
    struct Wearer {
        std::shared_ptr<Fitting<PersonSkin>> fitting = std::make_shared<Fitting<PersonSkin>>();
        /// Whose skin was asked for last, and what counts of it.
        Look look;
        Look recipe;
        /// What the skin was made for. Another one when clothes were read that somebody wears.
        const PersonModel* model = nullptr;
        std::shared_ptr<Search> search;
        std::uint64_t seen_in = 0;
    };

    /// False while it has to wait for the files.
    [[nodiscard]] bool has_files(Wearer& wearer, const std::shared_ptr<ImportedSkins>& others);

    PeopleShelf shelf_;
    /// Makes the tailor when the first skin is wanted, on the thread that needs it.
    struct Table;
    std::shared_ptr<Table> table_;
    dispatch_queue_t queue_;
    std::map<PlayerId, Wearer> wearers_;
    std::uint64_t frame_ = 0;
};

}  // namespace vw::client
