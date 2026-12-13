#include <VWClient/Render/PeopleStore.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>

#include <malloc/malloc.h>

#include <algorithm>
#include <chrono>
#include <format>
#include <mutex>
#include <utility>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;

double milliseconds_since(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

}  // namespace

std::shared_ptr<PeopleStore> PeopleStore::of(id<MTLDevice> device, id<MTLLibrary> shaders,
                                             const PictureLibrary::Source& source, const Numbers& first) {
    static std::mutex mutex;
    static std::vector<std::weak_ptr<PeopleStore>> all;
    const std::scoped_lock lock{mutex};
    std::erase_if(all, [](const std::weak_ptr<PeopleStore>& one) { return one.expired(); });
    for (const auto& one : all) {
        if (auto known = one.lock(); known != nullptr && known->device_ == device && known->source_ == source) {
            // A block keeps no copy of what a reference names.
            const auto wanted = first;
            dispatch_async(known->queue_, ^{
              std::ranges::for_each(wanted, [&](std::size_t number) { known->want(number); });
            });
            return known;
        }
    }
    const auto store = std::make_shared<PeopleStore>(device, shaders, source);
    all.push_back(store);
    const auto wanted = first;
    dispatch_async(store->queue_, ^{
      store->load(wanted);
    });
    return store;
}

void PeopleStore::load(const Numbers& first) {
    const auto start = Clock::now();
    // Files and pictures that were copied go at once, and not whenever this thread ends.
    @autoreleasepool {
        learn_notes();
    }
    StartupLog::write(models_.empty() ? "No people in this app, so the others are simple figures. See VW_PEOPLE_DIR"
                                      : std::format("People to draw: {}, known after {:.0f} ms", models_.size(),
                                                    milliseconds_since(start)));
    // Nobody undresses for a moment when the same people come with larger pictures.
    std::ranges::for_each(first, [&](std::size_t number) { want(number); });
    if (keeps_everybody_) {
        for (std::size_t i = 0; i < models_.size(); ++i) {
            want(i);
        }
    }
    read_wanted();
    for (std::size_t i = 0; i < models_.size() && !has_somebody_; ++i) {
        want(i);
        read_wanted();
    }
    has_looked_ = true;
}

/// Whoever chooses has to know the colors of all, which come from the pictures. None of them stay.
void PeopleStore::learn_notes() {
    auto notes = std::make_shared<std::vector<PersonNote>>();
    for (NSURL* url in PersonReading::files_in(source_.folder)) @autoreleasepool {
        PictureLibrary only_now{device_, source_};
        if (auto person = PersonReading::of(url, nullptr, device_, only_now)) {
            only_now.publish();
            if (!ClothesSet::is_file_name(person->name)) {
                cast_.add(person->name);
            }
            notes->push_back(person->learn({device_, shaders_, only_now}, source_.folder));
            models_.emplace_back();
        }
    }
    notes_ = std::move(notes);
}

PeopleStore::Numbers PeopleStore::next_wanted(std::size_t most) const {
    Numbers wanted;
    for (std::size_t i = 0; i < models_.size(); ++i) {
        if (models_[i].state == State::Wanted) {
            wanted.push_back(i);
        }
    }
    std::ranges::sort(wanted, {}, [&](std::size_t number) { return models_[number].wish.load(); });
    wanted.resize(std::min(wanted.size(), most));
    return wanted;
}

void PeopleStore::read_wanted() {
    constexpr std::size_t kAtOnce = 4;
    const auto start = Clock::now();
    OrderNote order;
    std::size_t count = 0;
    for (auto wanted = next_wanted(kAtOnce); !wanted.empty(); wanted = next_wanted(kAtOnce)) @autoreleasepool {
        count += wanted.size();
        read(wanted, order);
    }
    if (count == 0) {
        return;
    }
    StartupLog::write(std::format("Read {} people in {:.0f} ms. {}", count, milliseconds_since(start), order.in_words()));
    // The program would keep what is free again for later, and the system counts that as used.
    malloc_zone_pressure_relief(nullptr, 0);
    if (!std::exchange(is_tidied_, true)) {
        tidy_each_minute(shared_from_this());
    }
}

void PeopleStore::read(const Numbers& numbers, OrderNote& order) {
    std::vector<std::pair<Dressed*, PersonReading>> people;
    for (const auto number : numbers) @autoreleasepool {
        NSURL* url = PersonReading::file_of(source_.folder, (*notes_)[number].name);
        if (auto person = PersonReading::of(url, &order, device_, library_)) {
            people.emplace_back(&models_[number], *std::move(person));
        } else {
            models_[number].state = State::Broken;
            --waiting_;
        }
    }
    if (people.empty()) {
        return;
    }
    library_.publish();
    const PointColors points{device_, shaders_, library_};
    for (auto& [dressed, person] : people) @autoreleasepool {
        static_cast<void>(person.learn(points, source_.folder));
        put(*dressed, std::move(person));
    }
}

void PeopleStore::put(Dressed& dressed, PersonReading&& person) {
    dressed.pictures = person.pictures();
    for (const auto& name : dressed.pictures) {
        ++uses_[name];
    }
    dressed.model = std::move(person.model);
    dressed.was_used = true;
    dressed.state = State::There;
    has_somebody_ = true;
    --waiting_;
}

}  // namespace vw::client
