#include <VWServer/World/NearbyAvatars.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <utility>

namespace vw::server {

std::vector<wire::AvatarState> NearbyAvatars::seen_by(const PlayerSession& viewer,
                                                      const SessionTable& sessions) const {
    std::vector<std::pair<float, const wire::AvatarState*>> in_range;
    for (const auto& [peer, session] : sessions) {
        if (session.player() == viewer.player()) {
            continue;
        }
        const auto offset = offset_between(viewer.avatar().position(), session.avatar().position());
        if (const auto distance = length(offset); distance <= view_distance_) {
            in_range.emplace_back(distance, &session.avatar());
        }
    }
    std::ranges::sort(in_range, {}, &std::pair<float, const wire::AvatarState*>::first);

    std::vector<wire::AvatarState> avatars{viewer.avatar()};
    avatars.reserve(in_range.size() + 1);
    for (const auto& [distance, avatar] : in_range) {
        avatars.push_back(*avatar);
    }
    return avatars;
}

}  // namespace vw::server
