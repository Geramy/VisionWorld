#include <VWClient/Render/Wearables.hpp>

namespace vw::client {

void Wearables::add(avatar::LookSlot slot, avatar::LookItemId number, Thing thing) {
    const std::scoped_lock lock{mutex_};
    things_[{slot, number}] = std::move(thing);
}

Wearables::Thing Wearables::find(avatar::LookSlot slot, avatar::LookItemId number) const {
    const std::scoped_lock lock{mutex_};
    const auto found = things_.find({slot, number});
    return found == things_.end() ? nullptr : found->second;
}

}  // namespace vw::client
