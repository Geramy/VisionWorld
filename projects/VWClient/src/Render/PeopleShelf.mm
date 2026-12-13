#include <VWClient/Render/PeopleShelf.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>

#include <malloc/malloc.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {

PeopleShelf::Shared::Shared(id<MTLDevice> its_device, id<MTLLibrary> its_shaders,
                            const PictureLibrary::Source& its_source)
    : device(its_device),
      shaders(its_shaders),
      source(its_source),
      queue(dispatch_queue_create("People", dispatch_queue_attr_make_with_qos_class(
                                                DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0))),
      library(its_device, its_source) {}

PeopleShelf::PeopleShelf(id<MTLDevice> device, id<MTLLibrary> library, const PictureLibrary::Source& source)
    : shared_(shared_of(device, library, source)) {}

std::shared_ptr<PeopleShelf::Shared> PeopleShelf::shared_of(id<MTLDevice> device, id<MTLLibrary> library,
                                                            const PictureLibrary::Source& source) {
    static std::mutex mutex;
    static std::vector<std::weak_ptr<Shared>> all;
    const std::scoped_lock lock{mutex};
    std::erase_if(all, [](const std::weak_ptr<Shared>& one) { return one.expired(); });
    for (const auto& one : all) {
        if (auto known = one.lock(); known != nullptr && known->device == device && known->source == source) {
            return known;
        }
    }
    const auto shared = std::make_shared<Shared>(device, library, source);
    all.push_back(shared);
    dispatch_async(shared->queue, ^{
      // Files and pictures that were copied go at once, and not whenever this thread ends.
      @autoreleasepool {
          load(*shared);
      }
      // The program would keep what is free again for later, and the system counts that as used.
      malloc_zone_pressure_relief(nullptr, 0);
    });
    return shared;
}

void PeopleShelf::load(Shared& shared) {
    OrderNote order;
    NSURL* folder = shared.source.folder;
    const auto is_left_out = [&](NSURL* url) {
        return !shared.source.brings_all_clothes && ClothesSet::is_file_name(PersonReading::name_of(url));
    };
    NSArray<NSURL*>* files = PersonReading::files_in(folder);
    std::vector<PersonReading> people;
    for (NSURL* url in files) @autoreleasepool {
        if (is_left_out(url)) {
            continue;
        }
        if (auto person = PersonReading::of(url, order, shared.device, shared.library)) {
            if (!ClothesSet::is_file_name(person->name)) {
                shared.cast.add(person->name);
            }
            people.push_back(*std::move(person));
        }
    }
    shared.library.publish();
    auto notes = std::make_shared<std::vector<PersonNote>>();
    const PointColors points{shared.device, shared.shaders, shared.library};
    for (auto& person : people) @autoreleasepool {
        notes->push_back(person.learn(points, folder));
        put(shared, shared.models.emplace_back(), std::move(person));
    }
    people.clear();
    // Whoever chooses clothes has to know their colors, which come from the pictures.
    for (NSURL* url in files) @autoreleasepool {
        if (!is_left_out(url)) {
            continue;
        }
        PictureLibrary only_now{shared.device, shared.source};
        if (auto person = PersonReading::of(url, order, shared.device, only_now)) {
            only_now.publish();
            notes->push_back(person->learn({shared.device, shared.shaders, only_now}, folder));
            shared.models.emplace_back();
        }
    }
    shared.notes = std::move(notes);
    StartupLog::write(shared.models.empty()
                          ? "No people in this app, so the others are simple figures. See VW_PEOPLE_DIR"
                          : "People to draw: " + std::to_string(shared.models.size()) + ". " + order.in_words());
    shared.is_ready = true;
}

void PeopleShelf::load_wanted(Shared& shared) {
    OrderNote order;
    NSURL* folder = shared.source.folder;
    std::vector<std::pair<Dressed*, PersonReading>> people;
    for (std::size_t i = 0; i < shared.models.size(); ++i) @autoreleasepool {
        auto& dressed = shared.models[i];
        if (dressed.state != State::Wanted) {
            continue;
        }
        NSURL* url = PersonReading::file_of(folder, (*shared.notes)[i].name);
        if (auto person = PersonReading::of(url, order, shared.device, shared.library)) {
            people.emplace_back(&dressed, *std::move(person));
        } else {
            dressed.state = State::Broken;
        }
    }
    if (people.empty()) {
        return;
    }
    shared.library.publish();
    const PointColors points{shared.device, shared.shaders, shared.library};
    for (auto& [dressed, person] : people) @autoreleasepool {
        static_cast<void>(person.learn(points, folder));
        put(shared, *dressed, std::move(person));
    }
}

void PeopleShelf::put(Shared& shared, Dressed& dressed, PersonReading&& person) {
    dressed.pictures = person.pictures();
    for (const auto& name : dressed.pictures) {
        ++shared.uses[name];
    }
    dressed.model = std::move(person.model);
    dressed.was_used = true;
    dressed.state = State::There;
}

bool PeopleShelf::Dressed::use() {
    auto leaving = State::Leaving;
    if (state != State::There && !state.compare_exchange_strong(leaving, State::There)) {
        return false;
    }
    was_used.store(true, std::memory_order_relaxed);
    return true;
}

bool PeopleShelf::tidy(Shared& shared, TimePoint now) {
    bool has_clothes = false;
    bool has_free_pictures = false;
    // People in their own clothes come first, and they stay.
    for (auto i = shared.cast.size(); i < shared.models.size(); ++i) {
        auto& dressed = shared.models[i];
        if (auto leaving = State::Leaving; dressed.state.compare_exchange_strong(leaving, State::Left)) {
            dressed.model.reset();
            for (const auto& name : std::exchange(dressed.pictures, {})) {
                if (--shared.uses[name] == 0) {
                    shared.library.remove(name);
                    has_free_pictures = true;
                }
            }
            continue;
        }
        if (dressed.was_used.exchange(false)) {
            dressed.last_use.use(now);
        } else if (auto there = State::There; !dressed.last_use.is_recent(now)) {
            dressed.state.compare_exchange_strong(there, State::Leaving);
        }
        has_clothes = has_clothes || dressed.state == State::There || dressed.state == State::Leaving;
    }
    if (has_free_pictures) {
        shared.library.publish();
    }
    return has_clothes;
}

void PeopleShelf::tidy(TimePoint now) const {
    const auto& shared = shared_;
    dispatch_sync(shared->queue, ^{
      static_cast<void>(tidy(*shared, now));
    });
}

void PeopleShelf::tidy_each_minute(const std::shared_ptr<Shared>& shared) {
    const std::weak_ptr<Shared> later = shared;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 60 * NSEC_PER_SEC), shared->queue, ^{
      const auto known = later.lock();
      if (known == nullptr) {
          return;
      }
      @autoreleasepool {
          known->is_tidied = tidy(*known, std::chrono::steady_clock::now());
      }
      if (known->is_tidied) {
          tidy_each_minute(known);
      }
    });
}

PeopleShelf::Dressed* PeopleShelf::chosen_by(const avatar::AvatarLook& look) const {
    const auto& notes = *shared_->notes;
    const auto* chosen = PersonNote::worn_in(look, notes);
    return chosen == nullptr ? nullptr : &shared_->models[static_cast<std::size_t>(chosen - notes.data())];
}

bool PeopleShelf::is_waiting_for(const avatar::AvatarLook& look) const {
    const auto* dressed = chosen_by(look);
    const auto state = dressed == nullptr ? State::There : dressed->state.load();
    return state == State::Left || state == State::Wanted;
}

bool PeopleShelf::has_read_clothes() const {
    if (!shared_->is_ready) {
        return false;
    }
    // Those in other clothes come after all in their own.
    const auto own = static_cast<std::ptrdiff_t>(shared_->cast.size());
    return std::any_of(shared_->models.begin() + own, shared_->models.end(),
                       [](const Dressed& one) { return one.state == State::There; });
}

const PersonModel& PeopleShelf::model_of(PlayerId player, const avatar::AvatarLook* look) const {
    auto* dressed = look == nullptr ? nullptr : chosen_by(*look);
    if (dressed != nullptr && dressed->use()) {
        return *dressed->model;
    }
    if (auto left = State::Left; dressed != nullptr && dressed->state.compare_exchange_strong(left, State::Wanted)) {
        const auto shared = shared_;
        dispatch_async(shared->queue, ^{
          @autoreleasepool {
              load_wanted(*shared);
          }
          if (!std::exchange(shared->is_tidied, true)) {
              tidy_each_minute(shared);
          }
          malloc_zone_pressure_relief(nullptr, 0);
        });
    }
    if (dressed != nullptr) {
        if (const auto* own = PersonNote::named(look->person(), *shared_->notes)) {
            return *shared_->models[static_cast<std::size_t>(own - shared_->notes->data())].model;
        }
    }
    return *shared_->models[shared_->pick(player)].model;
}

}  // namespace vw::client
