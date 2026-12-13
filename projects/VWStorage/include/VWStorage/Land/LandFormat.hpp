#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Land/LandOwner.hpp>
#include <VWShared/Land/Subject.hpp>
#include <VWShared/Land/Term.hpp>
#include <VWShared/Land/TileSet.hpp>
#include <VWStorage/Postgres/Rows.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::storage {

/// How land is written in the tables. All of it is stored: never change what exists.
struct LandFormat {
    static constexpr std::size_t kTileBytes = land::Tile::kPerCity / 8;

    /// One bit for each tile, row after row along z, the lowest x in the lowest bit.
    [[nodiscard]] static ByteBuffer bytes_of(const land::TileSet& tiles);
    [[nodiscard]] static land::TileSet tiles_of(ByteView bytes);

    /// A subject as the columns subject_kind, subject and role.
    struct SubjectRow {
        std::int64_t kind = 0;
        std::int64_t subject = 0;
        std::int64_t role = kNoRole;
    };
    static constexpr std::int64_t kNoRole = -1;

    [[nodiscard]] static SubjectRow row_of(const land::Subject& subject);
    /// The kind must be one that `row_of` gives.
    [[nodiscard]] static land::Subject subject_of(const SubjectRow& row);

    /// Where a city lies: the columns middle_x, middle_y, middle_z, ahead_x, ahead_y and
    /// ahead_z from `column` on.
    [[nodiscard]] static land::CityPlace city_place(const Rows& rows, int row, int column) {
        const auto ahead = [&](int axis) {
            return static_cast<std::int32_t>(rows.integer(row, column + 3 + axis));
        };
        return {.middle = {rows.integer(row, column), rows.integer(row, column + 1),
                           rows.integer(row, column + 2)},
                .ahead = {.x = ahead(0), .y = ahead(1), .z = ahead(2)}};
    }

    /// Seconds since 1970. Empty for good.
    [[nodiscard]] static std::optional<std::int64_t> column_of(const land::Term& term) {
        return term.until ? std::optional{std::int64_t{term.until->time_since_epoch().count()}}
                          : std::nullopt;
    }
    [[nodiscard]] static land::Term term_of(std::optional<std::int64_t> seconds) {
        return {.until = seconds ? std::optional{land::Time{std::chrono::seconds{*seconds}}}
                                 : std::nullopt};
    }

    /// An owner or buyer as two columns, of which at most one is filled.
    template <typename Id>
    [[nodiscard]] static std::optional<Id> column_of(const std::optional<land::LandOwner>& owner) {
        const auto* id = owner ? std::get_if<Id>(&*owner) : nullptr;
        return id == nullptr ? std::nullopt : std::optional{*id};
    }
    [[nodiscard]] static std::optional<land::LandOwner> owner_of(std::optional<PersonId> person,
                                                                 std::optional<GroupId> group);
};

}  // namespace vw::storage
