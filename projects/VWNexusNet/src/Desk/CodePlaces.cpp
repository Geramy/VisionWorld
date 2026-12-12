#include <VWNexusNet/Desk/CodePlaces.hpp>

#include <algorithm>

namespace vw::nexus {

CodePlaces::Verdict CodePlaces::ask(const std::string& from, TimePoint now) {
    while (!taken_.empty() && now - taken_.front().first >= limits_.time) {
        taken_.pop_front();
    }
    const auto own = static_cast<std::size_t>(std::ranges::count_if(
        taken_, [&from](const auto& place) { return place.second == from; }));
    const auto is_crowded = taken_.size() >= limits_.crowded;
    if (own >= (is_crowded ? 1 : limits_.places_of_each)) {
        return Verdict::No;
    }
    if (taken_.size() >= limits_.places) {
        return Verdict::Later;
    }
    taken_.emplace_back(now, from);
    return Verdict::Yes;
}

}  // namespace vw::nexus
