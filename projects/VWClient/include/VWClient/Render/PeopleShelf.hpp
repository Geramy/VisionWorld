#pragma once

#include <VWClient/Render/PersonModel.hpp>
#include <VWClient/Render/PersonReading.hpp>
#include <VWClientCore/Body/Cast.hpp>
#include <VWClientCore/Look/PersonNote.hpp>
#include <VWClientCore/Timing/LastUse.hpp>
#include <VWShared/Core/Ids.hpp>

#import <Metal/Metal.h>

#include <atomic>
#include <cstddef>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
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

    /// True while they are being read, and for ever when there are none.
    [[nodiscard]] bool is_empty() const { return !shared_->is_ready || shared_->models.empty(); }

    /// True as soon as is_empty() will not change any more.
    [[nodiscard]] bool has_finished() const { return shared_->is_ready; }

    /// What can be said of them to someone who chooses. Null until all are there.
    [[nodiscard]] PeopleNotes notes() const { return shared_->is_ready ? shared_->notes : nullptr; }

    /// `look` is null for someone who has not chosen; see Cast. The same goes for a person
    /// that this app does not know. Clothes that nobody wore so far are read now, on another thread,
    /// and until then it is the person in their own. It must not be empty. Clothes go some minutes after
    /// their last call here, so ask again for each picture.
    [[nodiscard]] const PersonModel& model_of(PlayerId player, const avatar::AvatarLook* look) const;
    /// True while model_of() gives somebody in their own clothes, as others are still to be read.
    [[nodiscard]] bool is_waiting_for(const avatar::AvatarLook& look) const;
    /// Lets clothes go that nobody has worn for a while; see LastUse. It happens each minute by
    /// itself, and whoever calls this waits for it.
    void tidy(TimePoint now) const;
    /// Whether clothes are there that were left on the disk at first.
    [[nodiscard]] bool has_read_clothes() const;
    [[nodiscard]] Outfit outfit_of(PlayerId player) const {
        const std::scoped_lock lock{shared_->casting};
        return shared_->cast.outfit(player);
    }

    /// For more pictures of people. It lives as long as somebody has it.
    [[nodiscard]] std::shared_ptr<PictureLibrary> pictures() const { return {shared_, &shared_->library}; }

    /// For all people that are drawn after it.
    void bind_pictures(id<MTLRenderCommandEncoder> encoder) const { shared_->library.bind(encoder); }

private:
    /// Leaving is still there for who just took it, and gone the next time that somebody tidies up.
    enum class State { Left, Wanted, There, Leaving, Broken };
    /// A person in some clothes. The model does not change while it is there.
    struct Dressed {
        std::unique_ptr<const PersonModel> model;
        std::atomic<State> state{State::Left};
        /// Since somebody tidied up.
        std::atomic<bool> was_used{false};
        /// The rest is only for the queue.
        LastUse last_use;
        std::vector<std::string> pictures;

        /// Says whether it is there, and keeps it.
        [[nodiscard]] bool use();
    };
    struct Shared {
        Shared(id<MTLDevice> its_device, id<MTLLibrary> its_shaders, const PictureLibrary::Source& its_source);

        id<MTLDevice> device;
        id<MTLLibrary> shaders;
        PictureLibrary::Source source;
        dispatch_queue_t queue;
        PictureLibrary library;
        /// In the order of the notes.
        std::deque<Dressed> models;
        /// How many models use each picture. Only for the queue.
        std::map<std::string, std::size_t> uses;
        bool is_tidied = false;
        PeopleNotes notes;
        /// The cast remembers whom it picked, and the avatar page asks beside the world.
        [[nodiscard]] std::size_t pick(PlayerId player) {
            const std::scoped_lock lock{casting};
            return cast.pick(player);
        }
        std::mutex casting;
        Cast cast;
        std::atomic<bool> is_ready{false};
    };
    /// The same for all who ask for the same people, as long as one of them has it.
    [[nodiscard]] static std::shared_ptr<Shared> shared_of(id<MTLDevice> device, id<MTLLibrary> library,
                                                           const PictureLibrary::Source& source);
    static void load(Shared& shared);
    /// Reads all clothes that are wanted by now. Together, as room for more pictures costs a copy of all.
    static void load_wanted(Shared& shared);
    static void put(Shared& shared, Dressed& dressed, PersonReading&& person);
    /// False when there is nothing any more that may go.
    static bool tidy(Shared& shared, TimePoint now);
    static void tidy_each_minute(const std::shared_ptr<Shared>& shared);
    /// Null when nobody here looks like that.
    [[nodiscard]] Dressed* chosen_by(const avatar::AvatarLook& look) const;

    std::shared_ptr<Shared> shared_;
};

}  // namespace vw::client
