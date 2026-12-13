#pragma once

#include <VWClient/Render/OrderNote.hpp>
#include <VWClient/Render/PersonModel.hpp>
#include <VWClient/Render/PersonReading.hpp>
#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClientCore/Body/Cast.hpp>
#include <VWClientCore/Look/PersonNote.hpp>
#include <VWClientCore/Timing/LastUse.hpp>
#include <VWShared/Core/Ids.hpp>

#import <Metal/Metal.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace vw::client {

/// Keeps the models of those people whom somebody looks like, and no others. All are known by name and
/// colors from the start; see notes(). Reading and letting go happen on a queue of its own, so nobody
/// ever waits here. Somebody is always there, to stand in for those who are still on their way.
class PeopleStore : public std::enable_shared_from_this<PeopleStore> {
public:
    using Numbers = std::vector<std::size_t>;

    /// The same one for all who ask for the same people, as long as one of them has it. It is ready when
    /// `first` are there, which count like the notes.
    [[nodiscard]] static std::shared_ptr<PeopleStore> of(id<MTLDevice> device, id<MTLLibrary> shaders,
                                                         const PictureLibrary::Source& source, const Numbers& first);
    /// For of().
    PeopleStore(id<MTLDevice> device, id<MTLLibrary> shaders, const PictureLibrary::Source& source);

    /// False while nothing is known, and for ever without people.
    [[nodiscard]] bool has_somebody() const { return has_somebody_; }
    [[nodiscard]] bool has_looked() const { return has_looked_; }
    /// True when nobody is on their way.
    [[nodiscard]] bool is_calm() const { return has_looked_ && waiting_ == 0; }
    /// Those in their own clothes first. Only after has_looked(), as all that follows.
    [[nodiscard]] const PeopleNotes& notes() const { return notes_; }
    [[nodiscard]] std::size_t pick(PlayerId player);
    [[nodiscard]] Outfit outfit(PlayerId player);

    /// Null when the model is not there. Ask again for each picture: it goes some minutes after the last time.
    [[nodiscard]] const PersonModel* use(std::size_t number, PlayerId player);
    /// Who was drawn for this player before, or anybody.
    [[nodiscard]] const PersonModel& stand_in(PlayerId player);
    /// Reads it, if nobody did.
    void want(std::size_t number);
    /// For tools that compare pictures: all in their own clothes come now, and nobody goes.
    void keep_everybody();
    [[nodiscard]] bool is_coming(std::size_t number) const;
    [[nodiscard]] bool is_broken(std::size_t number) const { return models_[number].state == State::Broken; }
    [[nodiscard]] Numbers all_there() const;

    /// Lets go of those whom nobody used for a while; see LastUse. Once a minute by itself. Waits until it is done.
    void tidy(TimePoint now);

    [[nodiscard]] PictureLibrary& library() { return library_; }

private:
    /// Leaving is still there for who just took it, and gone the next time that somebody tidies up.
    enum class State { Left, Wanted, There, Leaving, Broken };
    struct Dressed {
        /// Does not change while it is there.
        std::unique_ptr<const PersonModel> model;
        std::atomic<State> state{State::Left};
        /// Since somebody tidied up.
        std::atomic<bool> was_used{false};
        std::atomic<PlayerId> last_player{};
        /// Who was wanted first is read first.
        std::atomic<std::uint64_t> wish{0};
        /// The rest is only for the queue.
        LastUse last_use;
        std::vector<std::string> pictures;
    };

    void load(const Numbers& first);
    void learn_notes();
    void read_wanted();
    /// At most so many at once, as room for more pictures costs a copy of all.
    [[nodiscard]] Numbers next_wanted(std::size_t most) const;
    void read(const Numbers& numbers, OrderNote& order);
    void put(Dressed& dressed, PersonReading&& person);
    void let_go(Dressed& dressed);
    /// False when there is nothing any more that may go.
    bool tidy_now(TimePoint now);
    static void tidy_each_minute(const std::shared_ptr<PeopleStore>& store);

    id<MTLDevice> device_;
    id<MTLLibrary> shaders_;
    PictureLibrary::Source source_;
    dispatch_queue_t queue_;
    PictureLibrary library_;
    /// In the order of the notes.
    std::deque<Dressed> models_;
    PeopleNotes notes_;
    /// How many models use each picture. Only for the queue, as the next one.
    std::map<std::string, std::size_t> uses_;
    bool is_tidied_ = false;
    /// The cast remembers whom it picked, and the avatar page asks beside the world.
    std::mutex casting_;
    Cast cast_;
    std::atomic<std::uint64_t> wishes_{0};
    std::atomic<std::size_t> waiting_{0};
    std::atomic<bool> keeps_everybody_;
    std::atomic<bool> has_somebody_{false};
    std::atomic<bool> has_looked_{false};
};

}  // namespace vw::client
