#pragma once

#include <VWClient/Render/PersonModel.hpp>
#include <VWClientCore/Body/Cast.hpp>
#include <VWClientCore/Look/PersonNote.hpp>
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
    /// `source.folder` holds what tools/avatar/pack_people.py wrote.
    PeopleShelf(id<MTLDevice> device, id<MTLLibrary> library, const PictureLibrary::Source& source);

    /// True for a copy, which shares its models.
    [[nodiscard]] bool operator==(const PeopleShelf& other) const { return shared_ == other.shared_; }

    /// Empty until all are there, and for ever when there are none.
    [[nodiscard]] const std::vector<PersonModel>& models() const;

    /// True as soon as models() will not change any more.
    [[nodiscard]] bool has_finished() const { return shared_->is_ready; }

    /// What can be said of them to someone who chooses. Null until all are there.
    [[nodiscard]] PeopleNotes notes() const { return shared_->is_ready ? shared_->notes : nullptr; }

    /// `look` is null for someone who has not chosen; see Cast. The same goes for a person
    /// that this app does not know. `models()` must not be empty.
    [[nodiscard]] const PersonModel& model_of(PlayerId player, const avatar::AvatarLook* look) const;
    [[nodiscard]] Outfit outfit_of(PlayerId player) const { return shared_->cast.outfit(player); }

    /// For more pictures of people. It lives as long as somebody has it.
    [[nodiscard]] std::shared_ptr<PictureLibrary> pictures() const { return {shared_, &shared_->library}; }

    /// For all people that are drawn after it.
    void bind_pictures(id<MTLRenderCommandEncoder> encoder) const { shared_->library.bind(encoder); }

private:
    struct Shared {
        Shared(id<MTLDevice> device, const PictureLibrary::Source& source) : library(device, source) {}

        PictureLibrary library;
        std::vector<PersonModel> models;
        PeopleNotes notes;
        Cast cast;
        std::atomic<bool> is_ready{false};
    };
    static void load(Shared& shared, id<MTLDevice> device, id<MTLLibrary> library, NSURL* folder);

    std::shared_ptr<Shared> shared_;
};

}  // namespace vw::client
