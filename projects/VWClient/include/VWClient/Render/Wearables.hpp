#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClientCore/Body/JoinedBody.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <map>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace vw::client {

/// Something to wear on a point of the body, such as glasses or a hat.
struct WearableThing {
    ThingMesh mesh;
    /// As many as the mesh says. Part 0 is never dyed.
    std::vector<VWPersonSurface> surfaces;
    avatar::BodyPoint point{};
};

/// All that the app has to wear, by slot and number. Any thread may ask.
class Wearables {
public:
    using Thing = std::shared_ptr<const WearableThing>;

    void add(avatar::LookSlot slot, avatar::LookItemId number, Thing thing);
    /// Null for what this app does not know.
    [[nodiscard]] Thing find(avatar::LookSlot slot, avatar::LookItemId number) const;

private:
    mutable std::mutex mutex_;
    std::map<std::pair<avatar::LookSlot, avatar::LookItemId>, Thing> things_;
};

}  // namespace vw::client
