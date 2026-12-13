#pragma once

#include <VWShared/Land/CityUses.hpp>
#include <VWShared/Land/OwnArea.hpp>

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::client {

/// How the large map shows a city. A shader knows the values.
enum class CityLook : std::uint8_t {
    /// The server has not told yet.
    Unknown = 0,
    Free = 1,
    /// Some pieces belong to others, and the rest can be claimed.
    PartlyFree = 2,
    /// It belongs to others.
    Taken = 3,
    /// The player or one of their groups has land there.
    Own = 4,
    /// Nobody can claim it.
    KeptForAll = 5,
};

/// The cities around the middle of the large map.
class CityMap {
public:
    static constexpr auto kPerSide = land::CitySquare::kPerSide;

    CityMap(const land::CityUses& uses, const std::vector<land::OwnArea>& own_land);

    [[nodiscard]] CityLook look_of(const land::CityPlace& place) const;

    /// The city with the lowest x and z.
    [[nodiscard]] const land::CityPlace& first() const { return square_.corner; }
    /// All of them, row after row along z.
    [[nodiscard]] std::span<const CityLook> looks() const { return looks_; }

private:
    land::CitySquare square_;
    std::array<CityLook, land::CitySquare::kCount> looks_{};
};

}  // namespace vw::client
