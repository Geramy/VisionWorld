#include <VWClientCore/Waypoints/HiddenWaypoints.hpp>

#include <charconv>
#include <format>

namespace vw::client {
namespace {

/// Takes a number and the character behind it away from the beginning of `text`.
bool take(std::string_view& text, auto& number, char behind) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    text.remove_prefix(static_cast<std::size_t>(end - text.data()));
    if (error != std::errc{} || !text.starts_with(behind)) {
        return false;
    }
    text.remove_prefix(1);
    return true;
}

}  // namespace

HiddenWaypoints::HiddenWaypoints(std::string_view text) {
    unsigned kind = 0;
    std::uint64_t number = 0;
    while (take(text, kind, ':') && take(text, number, ' ')) {
        if (kind <= static_cast<unsigned>(WaypointKind::Marked)) {
            ids_.insert({static_cast<WaypointKind>(kind), number});
        }
    }
}

std::string HiddenWaypoints::text() const {
    std::string text;
    for (const auto& [kind, number] : ids_) {
        text += std::format("{}:{} ", static_cast<unsigned>(kind), number);
    }
    return text;
}

}  // namespace vw::client
