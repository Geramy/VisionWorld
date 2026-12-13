#include <VWClient/Render/PeopleStore.hpp>

#include <algorithm>
#include <chrono>
#include <mutex>
#include <utility>

namespace vw::client {

PeopleStore::PeopleStore(id<MTLDevice> device, id<MTLLibrary> shaders, const PictureLibrary::Source& source)
    : device_(device),
      shaders_(shaders),
      source_(source),
      queue_(dispatch_queue_create("People", dispatch_queue_attr_make_with_qos_class(
                                                 DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0))),
      library_(device, source),
      keeps_everybody_(source.brings_everybody) {}

std::size_t PeopleStore::pick(PlayerId player) {
    const std::scoped_lock lock{casting_};
    return cast_.pick(player);
}

Outfit PeopleStore::outfit(PlayerId player) {
    const std::scoped_lock lock{casting_};
    return cast_.outfit(player);
}

const PersonModel* PeopleStore::use(std::size_t number, PlayerId player) {
    auto& dressed = models_[number];
    auto leaving = State::Leaving;
    if (dressed.state != State::There && !dressed.state.compare_exchange_strong(leaving, State::There)) {
        return nullptr;
    }
    dressed.was_used.store(true, std::memory_order_relaxed);
    dressed.last_player.store(player, std::memory_order_relaxed);
    return dressed.model.get();
}

const PersonModel& PeopleStore::stand_in(PlayerId player) {
    const auto before = std::ranges::find(models_, player, [](const Dressed& one) { return one.last_player.load(); });
    if (before != models_.end()) {
        if (const auto* model = use(static_cast<std::size_t>(before - models_.begin()), player)) {
            return *model;
        }
    }
    for (std::size_t i = 0;; i = (i + 1) % models_.size()) {
        if (const auto* model = use(i, PlayerId{})) {
            return *model;
        }
    }
}

void PeopleStore::want(std::size_t number) {
    auto& dressed = models_[number];
    auto left = State::Left;
    if (dressed.state != State::Left) {
        return;
    }
    dressed.wish = ++wishes_;
    ++waiting_;
    if (!dressed.state.compare_exchange_strong(left, State::Wanted)) {
        --waiting_;
        return;
    }
    const auto store = shared_from_this();
    dispatch_async(queue_, ^{
      store->read_wanted();
    });
}

void PeopleStore::keep_everybody() {
    keeps_everybody_ = true;
    for (std::size_t i = 0; i < cast_.size(); ++i) {
        want(i);
    }
}

bool PeopleStore::is_coming(std::size_t number) const {
    const auto state = models_[number].state.load();
    return state == State::Left || state == State::Wanted;
}

PeopleStore::Numbers PeopleStore::all_there() const {
    Numbers all;
    for (std::size_t i = 0; i < models_.size(); ++i) {
        if (models_[i].state == State::There) {
            all.push_back(i);
        }
    }
    return all;
}

void PeopleStore::let_go(Dressed& dressed) {
    dressed.model.reset();
    for (const auto& name : std::exchange(dressed.pictures, {})) {
        if (--uses_[name] == 0) {
            library_.remove(name);
        }
    }
}

bool PeopleStore::tidy_now(TimePoint now) {
    if (keeps_everybody_) {
        return false;
    }
    const auto own_clothes = static_cast<std::ptrdiff_t>(cast_.size());
    auto stand_ins = std::count_if(models_.begin(), models_.begin() + own_clothes,
                                   [](const Dressed& one) { return one.state == State::There; });
    bool has_gone = false;
    bool may_go = false;
    for (std::size_t i = 0; i < models_.size(); ++i) {
        auto& dressed = models_[i];
        if (auto leaving = State::Leaving; dressed.state.compare_exchange_strong(leaving, State::Left)) {
            let_go(dressed);
            has_gone = true;
            continue;
        }
        if (dressed.was_used.exchange(false)) {
            dressed.last_use.use(now);
        }
        const bool is_stand_in = i < cast_.size();
        auto there = State::There;
        if (dressed.state == State::There && !dressed.last_use.is_recent(now) && (!is_stand_in || stand_ins > 1) &&
            dressed.state.compare_exchange_strong(there, State::Leaving)) {
            stand_ins -= is_stand_in ? 1 : 0;
        }
        may_go = may_go || dressed.state == State::There || dressed.state == State::Leaving;
    }
    if (has_gone) {
        library_.publish();
    }
    return may_go;
}

void PeopleStore::tidy(TimePoint now) {
    const auto store = shared_from_this();
    dispatch_sync(queue_, ^{
      static_cast<void>(store->tidy_now(now));
    });
}

void PeopleStore::tidy_each_minute(const std::shared_ptr<PeopleStore>& store) {
    const std::weak_ptr<PeopleStore> later = store;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 60 * NSEC_PER_SEC), store->queue_, ^{
      const auto known = later.lock();
      if (known == nullptr) {
          return;
      }
      @autoreleasepool {
          known->is_tidied_ = known->tidy_now(std::chrono::steady_clock::now());
      }
      if (known->is_tidied_) {
          tidy_each_minute(known);
      }
    });
}

}  // namespace vw::client
