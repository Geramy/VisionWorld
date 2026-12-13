#pragma once

#include <VWSchemas/common/Land_generated.h>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/LandOwner.hpp>
#include <VWShared/Land/Refusal.hpp>
#include <VWShared/Land/Subject.hpp>
#include <VWShared/Land/Term.hpp>
#include <VWShared/Land/Tile.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <cstdint>
#include <optional>

namespace vw::packets {

/// Land as it travels in packets. Reading gives nothing for what makes no sense.
struct LandWire {
    /// Values are part of the protocol: never reuse or renumber one.
    enum class SubjectKind : std::uint8_t {
        Person = 0,
        Group = 1,
        GroupRole = 2,
        OwnersFriends = 3,
        Neighbours = 4,
        Everyone = 5,
    };

    [[nodiscard]] static wire::CityPlace write(const land::CityPlace& place) {
        return {position_of(place.middle), place.ahead.x, place.ahead.y, place.ahead.z};
    }
    /// Empty for numbers that are no square on the ground.
    [[nodiscard]] static std::optional<land::CityPlace> read(const wire::CityPlace& place) {
        const land::CityPlace read{
            .middle = place_of(place.middle()),
            .ahead = {.x = place.ahead_x(), .y = place.ahead_y(), .z = place.ahead_z()}};
        return read.is_valid() ? std::optional{read} : std::nullopt;
    }

    [[nodiscard]] static wire::LandOwner write(const land::LandOwner& owner);
    [[nodiscard]] static land::LandOwner read(const wire::LandOwner& owner);

    [[nodiscard]] static wire::Subject write(const land::Subject& subject);
    [[nodiscard]] static std::optional<land::Subject> read(const wire::Subject& subject);

    [[nodiscard]] static wire::Tiles write(const land::TileSet& tiles);
    [[nodiscard]] static land::TileSet read(const wire::Tiles& tiles);

    /// Seconds since 1970, or 0 for good.
    [[nodiscard]] static std::int64_t write(const land::Term& term);
    [[nodiscard]] static land::Term read_term(std::int64_t until);

    /// 0 for none, or else one more than its value.
    [[nodiscard]] static std::uint8_t write_refusal(const std::optional<land::Refusal>& refusal) {
        return refusal ? static_cast<std::uint8_t>(static_cast<unsigned>(*refusal) + 1U)
                       : std::uint8_t{0};
    }
    [[nodiscard]] static bool is_refusal(std::uint8_t written) {
        return written <= static_cast<unsigned>(land::kLastRefusal) + 1U;
    }
    [[nodiscard]] static std::optional<land::Refusal> read_refusal(std::uint8_t written) {
        return written == 0 ? std::nullopt
                            : std::optional{land::Refusal{static_cast<std::uint8_t>(written - 1U)}};
    }

    /// The tile must be in a city.
    [[nodiscard]] static std::uint16_t write(const land::Tile& tile) {
        return static_cast<std::uint16_t>(tile.index());
    }
    [[nodiscard]] static std::optional<land::Tile> read_tile(std::uint16_t index) {
        return index < land::Tile::kPerCity
                   ? std::optional{land::Tile{.x = index % land::Tile::kPerSide,
                                              .z = index / land::Tile::kPerSide}}
                   : std::nullopt;
    }
};

}  // namespace vw::packets
