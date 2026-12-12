#include <VWClientCore/Body/Cast.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>

namespace vw::client {

void Cast::add(std::string_view name) {
    // FNV-1a, which is the same on every device.
    std::uint64_t number = 0xCBF2'9CE4'8422'2325ULL;
    for (const char letter : name) {
        number = (number ^ static_cast<unsigned char>(letter)) * 0x100'0000'01B3ULL;
    }
    names_.push_back(number);
}

std::size_t Cast::pick(PlayerId player) const {
    // Each of the cast draws a number for this player, and the highest wins.
    const auto drawn = [player](std::uint64_t name) {
        return body::trait(name ^ body::trait_bits(static_cast<std::uint64_t>(player), 0), 0);
    };
    return static_cast<std::size_t>(std::ranges::max_element(names_, {}, drawn) - names_.begin());
}

}  // namespace vw::client
