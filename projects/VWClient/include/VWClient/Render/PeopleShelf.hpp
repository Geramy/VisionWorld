#pragma once

#include <VWClient/Render/PersonModel.hpp>
#include <VWClientCore/Body/Cast.hpp>
#include <VWShared/Core/Ids.hpp>

#import <Metal/Metal.h>

#include <atomic>
#include <memory>
#include <vector>

namespace vw::client {

/// Every look that the app brought along. They are read on another thread, so that
/// nobody has to wait for them at the entrance. An app without any still runs: the
/// simple figures stand in for them.
class PeopleShelf {
public:
    /// `folder` holds what tools/avatar/pack_people.py wrote.
    PeopleShelf(id<MTLDevice> device, NSURL* folder);

    /// Empty until all are there, and for ever when there are none.
    [[nodiscard]] const std::vector<PersonModel>& models() const;

    /// True as soon as models() will not change any more.
    [[nodiscard]] bool has_finished() const { return shared_->is_ready; }

    /// See Cast. `models()` must not be empty.
    [[nodiscard]] const PersonModel& model_of(PlayerId player) const;
    [[nodiscard]] Outfit outfit_of(PlayerId player) const { return shared_->cast.outfit(player); }

    /// For all people that are drawn after it.
    void bind_pictures(id<MTLRenderCommandEncoder> encoder) const { shared_->library.bind(encoder); }

private:
    struct Shared {
        Shared(id<MTLDevice> device, NSURL* folder) : library(device, folder) {}

        PictureLibrary library;
        std::vector<PersonModel> models;
        Cast cast;
        std::atomic<bool> is_ready{false};
    };
    static void load(Shared& shared, id<MTLDevice> device, NSURL* folder);

    std::shared_ptr<Shared> shared_;
};

}  // namespace vw::client
