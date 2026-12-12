#include <VWServer/Presence/ArrivalLimit.hpp>

namespace vw::server {

bool ArrivalLimit::allows(const std::string& origin, TimePoint now) {
    forget_the_rested(now);
    const auto found = rested_at_.find(origin);
    const auto rested_at = (found == rested_at_.end() ? now : found->second) + time_each_;
    if (rested_at - now > max_wait_) {
        return false;
    }
    rested_at_.insert_or_assign(origin, rested_at);
    return true;
}

void ArrivalLimit::forget_the_rested(TimePoint now) {
    std::erase_if(rested_at_, [&](const auto& entry) { return entry.second <= now; });
}

}  // namespace vw::server
