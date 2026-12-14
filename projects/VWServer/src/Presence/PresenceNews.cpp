#include <VWServer/Presence/PresenceNews.hpp>

#include <algorithm>

namespace vw::server {

void PresenceNews::sort_by_slot(const SessionTable& sessions) {
    std::ranges::fill(by_slot_, nullptr);
    sessions.each_avatar([&](const PlayerSession& session) {
        if (session.slot() >= by_slot_.size()) {
            by_slot_.resize(session.slot() + 1, nullptr);
            views_.resize(session.slot() + 1, PresenceView{view_distance_});
        }
        by_slot_[session.slot()] = &session;
    });
}

}  // namespace vw::server
