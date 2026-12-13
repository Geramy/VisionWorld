#pragma once

#include <VWClient/Render/PeopleStore.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace vw::client {

/// Every look that the app brought along. A person is read on another thread when the first
/// player looks like them, and goes some minutes after the last one. An app without any still
/// runs: the simple figures stand in for them.
class PeopleShelf {
public:
    /// `source.folder` holds what tools/avatar/pack_people.py wrote. Those who are there in `like`
    /// come at once.
    PeopleShelf(id<MTLDevice> device, id<MTLLibrary> library, const PictureLibrary::Source& source,
                const PeopleShelf* like = nullptr)
        : store_(PeopleStore::of(device, library, source, like == nullptr ? PeopleStore::Numbers{}
                                                                         : like->store_->all_there())) {}

    /// True for a copy, which shares its models.
    [[nodiscard]] bool operator==(const PeopleShelf& other) const { return store_ == other.store_; }

    /// True until the first one is there, and for ever when there are none.
    [[nodiscard]] bool is_empty() const { return !store_->has_looked() || !store_->has_somebody(); }

    /// False while somebody is being read.
    [[nodiscard]] bool has_finished() const { return store_->is_calm(); }

    /// What can be said of them to someone who chooses. Null until all are known.
    [[nodiscard]] PeopleNotes notes() const { return store_->has_looked() ? store_->notes() : nullptr; }

    /// `look` is null for someone who has not chosen; see Cast. The same goes for a person
    /// that this app does not know. Whoever is not there yet is read now, on another thread, and
    /// until then somebody else stands in. It must not be empty. Ask again for each picture.
    [[nodiscard]] const PersonModel& model_of(PlayerId player, const avatar::AvatarLook* look) const;
    /// True while model_of() gives somebody else.
    [[nodiscard]] bool is_waiting_for(const avatar::AvatarLook& look) const;
    [[nodiscard]] Outfit outfit_of(PlayerId player) const { return store_->outfit(player); }

    /// See PeopleStore::keep_everybody().
    void keep_everybody() const { store_->keep_everybody(); }
    /// See PeopleStore::tidy().
    void tidy(TimePoint now) const { store_->tidy(now); }

    /// For more pictures of people. It lives as long as somebody has it.
    [[nodiscard]] std::shared_ptr<PictureLibrary> pictures() const { return {store_, &store_->library()}; }

    /// For all people that are drawn after it.
    void bind_pictures(id<MTLRenderCommandEncoder> encoder) const { store_->library().bind(encoder); }

private:
    /// Counts like the notes. Empty when nobody here looks like that.
    [[nodiscard]] std::optional<std::size_t> number_of(const avatar::AvatarLook& look) const;

    std::shared_ptr<PeopleStore> store_;
};

}  // namespace vw::client
