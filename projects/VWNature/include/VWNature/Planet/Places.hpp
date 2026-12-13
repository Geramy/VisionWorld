#pragma once

#include <VWShared/Globe/Vector.hpp>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace vw::nature {

/// The names on the planet and where people start, from a text that anybody can change. The
/// land does not depend on it.
struct Places {
    enum class Kind : std::uint8_t { Start, Continent, Sea, Mountains, Region, Islands, River };

    struct Place {
        Kind kind = Kind::Region;
        std::string name;
        /// From the centre, with length 1.
        globe::Vector direction;
    };

    /// Each line holds what it is, the name, degrees north and degrees east, with tabs
    /// between them. Lines that begin with # do not count. Throws std::runtime_error with
    /// the number of a line that cannot be read.
    [[nodiscard]] static std::vector<Place> read(std::string_view text);
    /// Those of resources/places.txt, as this program was built.
    [[nodiscard]] static const std::vector<Place>& usual();
    /// Where newcomers arrive: the first start among some places. Throws std::runtime_error if
    /// there is none.
    [[nodiscard]] static const Place& first_start(const std::vector<Place>& places);

    [[nodiscard]] static globe::Vector direction_at(double degrees_north, double degrees_east);
};

}  // namespace vw::nature
