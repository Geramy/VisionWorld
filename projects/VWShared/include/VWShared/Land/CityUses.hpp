#pragma once

#include <VWShared/Land/CityPlace.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace vw::land {

/// What a map shows of a city. Values are part of the protocol: add new ones at the end.
enum class CityUse : std::uint8_t {
    /// Nobody has claimed it.
    Free,
    /// Its owner let it go while others kept their pieces. The rest can be claimed.
    PartlyFree,
    Owned,
    /// It belongs to all, so nobody can claim it.
    KeptForAll,
};

/// Many cities at once: enough for the widest map, wherever in the middle city one looks.
struct CitySquare {
    static constexpr std::int32_t kPerSide = 40;
    static constexpr std::size_t kCount = std::size_t{kPerSide} * kPerSide;
    static constexpr auto kLastCorner = std::numeric_limits<std::int32_t>::max() - kPerSide + 1;

    /// With this city in the middle, or as near to it as the edge of the world lets it.
    [[nodiscard]] static CitySquare around(const CityPlace& middle);

    /// False when it reaches beyond the last city.
    [[nodiscard]] bool is_valid() const {
        return corner.x <= kLastCorner && corner.z <= kLastCorner;
    }

    /// Empty for a city outside.
    [[nodiscard]] std::optional<std::size_t> index_of(const CityPlace& place) const;
    [[nodiscard]] CityPlace place_at(std::size_t index) const {
        const auto along = static_cast<std::int32_t>(index);
        return {.x = corner.x + along % kPerSide, .z = corner.z + along / kPerSide};
    }

    [[nodiscard]] bool operator==(const CitySquare&) const = default;

    /// The city with the lowest x and z.
    CityPlace corner;
};

struct CityUses {
    /// Empty for a city outside the square.
    [[nodiscard]] std::optional<CityUse> at(const CityPlace& place) const {
        const auto index = square.index_of(place);
        return index ? std::optional{uses[*index]} : std::nullopt;
    }
    [[nodiscard]] bool operator==(const CityUses&) const = default;

    CitySquare square;
    /// Row after row along z.
    std::array<CityUse, CitySquare::kCount> uses{};
};

}  // namespace vw::land
