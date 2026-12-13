#include <VWClientCore/Names/NameShelf.hpp>

#include <algorithm>
#include <bit>

namespace vw::client {

NameShelf::NameShelf(std::size_t places, std::uint32_t frames_in_flight)
    : places_(places), frames_in_flight_(frames_in_flight) {}

std::optional<std::size_t> NameShelf::find(std::string_view name) {
    const auto found = std::ranges::find_if(
        places_, [&](const Place& place) { return place.needed_at > 0 && place.name == name; });
    if (found == places_.end()) {
        return std::nullopt;
    }
    found->needed_at = frame_;
    return static_cast<std::size_t>(found - places_.begin());
}

std::optional<std::size_t> NameShelf::put(std::string_view name) {
    const auto oldest = std::ranges::min_element(places_, {}, &Place::needed_at);
    const bool is_free = oldest != places_.end() &&
                         (oldest->needed_at == 0 || frame_ - oldest->needed_at > frames_in_flight_);
    if (!is_free) {
        return std::nullopt;
    }
    *oldest = {std::string{name}, frame_};
    return static_cast<std::size_t>(oldest - places_.begin());
}

std::size_t NameShelf::room_for(std::size_t place, std::size_t most) {
    constexpr std::size_t kFewest = 8;
    return std::min(std::max(std::bit_ceil(place + 1), kFewest), most);
}

}  // namespace vw::client
