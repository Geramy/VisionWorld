#include <VWServer/Presence/KeptPlaces.hpp>

namespace vw::server {

void KeptPlaces::keep(const std::optional<PersonKey>& person, const PlayerSession* session,
                      std::uint32_t now) {
    forget_old(now);
    if (person && session != nullptr) {
        const auto& avatar = session->avatar();
        places_.insert_or_assign(*person, std::pair{Place{avatar.position(), avatar.yaw()}, now});
    }
}

std::optional<KeptPlaces::Place> KeptPlaces::take(const std::optional<PersonKey>& person,
                                                  std::uint32_t now) {
    const auto found = person ? places_.find(*person) : places_.end();
    if (found == places_.end()) {
        return std::nullopt;
    }
    const auto [place, since] = found->second;
    places_.erase(found);
    return now - since <= ticks_kept_ ? std::optional{place} : std::nullopt;
}

// Looks through all of them, so not for everyone who leaves.
void KeptPlaces::forget_old(std::uint32_t now) {
    if (now - looked_at_ < ticks_kept_ / kMinutes) {
        return;
    }
    looked_at_ = now;
    std::erase_if(places_, [&](const auto& entry) {
        return now - entry.second.second > ticks_kept_;
    });
}

}  // namespace vw::server
