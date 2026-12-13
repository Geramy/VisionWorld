#pragma once

#include <VWInventory/Rules/InventoryRules.hpp>
#include <VWSchemas/inventory/PlaceMark_generated.h>
#include <VWShared/Globe/Place.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vw::inventory {

inline constexpr PersonId kAnn{1};
inline constexpr PersonId kBob{2};
inline constexpr land::Time kNow{std::chrono::seconds{1'000'000}};

[[nodiscard]] inline ByteBuffer text(std::string_view words) {
    const auto bytes = std::as_bytes(std::span{words});
    return {bytes.begin(), bytes.end()};
}

/// Straight above the point where longitude 0 meets the equator.
[[nodiscard]] inline ByteBuffer place(double metres_from_centre, float yaw = 1.0F) {
    ByteBuffer bytes;
    const auto steps = static_cast<std::int64_t>(metres_from_centre * globe::Place::kStepsPerMetre);
    packets::StructPayload<wire::PlaceMark>::append({{0, 0, steps}, yaw}, bytes);
    return bytes;
}

/// The inventory of Ann, on which each request is carried out at once.
class InventoryFixture : public testing::Test {
protected:
    static constexpr EntryId kNotes{5};
    static constexpr EntryId kTrash = HomeFolders::kTrash;

    /// Why it was refused, or nothing when it was carried out.
    template <typename... Wanted, typename... Given>
    std::optional<land::Refusal> run(InventoryRules::Result (InventoryRules::*rule)(Wanted...) const,
                                     const Given&... given) {
        const auto edits = (InventoryRules{{.tree = tree_,
                                            .ids = ids_,
                                            .owner = kAnn,
                                            .now = now_,
                                            .limits = limits_}}.*rule)(given...);
        if (!edits) {
            return edits.refusal();
        }
        tree_.apply(edits->entries);
        last_ = *edits;
        return std::nullopt;
    }

    EntryId folder(const std::string& name, EntryId in = kTop) {
        EXPECT_EQ(run(&InventoryRules::make_folder, in, name), std::nullopt) << name;
        return last_.entries.put.front().id;
    }
    EntryId note(const std::string& name, EntryId in = kNotes) {
        EXPECT_EQ(run(&InventoryRules::keep, in, EntryKind::Note, name, text("Words")), std::nullopt);
        return last_.entries.put.front().id;
    }
    /// Something that Ann got from someone who kept rights back.
    EntryId gift(const std::string& name, Rights allowed, EntryId in = kTop) {
        const auto id = ids_.take<EntryId>();
        tree_.apply({.put = {{.id = id,
                              .folder = in,
                              .kind = EntryKind::Thing,
                              .name = name,
                              .maker = kBob,
                              .allowed = allowed,
                              .next_owner = allowed}},
                     .gone = {}});
        return id;
    }

    [[nodiscard]] const Entry& at(EntryId id) const { return *tree_.find(id); }
    /// The way to an entry in words, as in "Things/Garden".
    [[nodiscard]] std::string way_to(EntryId id) const {
        std::string way;
        for (const auto step : tree_.path_to(id)) {
            way += (way.empty() ? "" : "/") + tree_.name_of(step);
        }
        return way;
    }

    EntryTree tree_;
    land::IdSource ids_ = [] {
        land::IdSource ids{0};
        ids.continue_after(HomeFolders::kFirstOwnId - 1);
        return ids;
    }();
    land::Time now_ = kNow;
    InventoryLimits limits_;
    InventoryEdits last_;
};

}  // namespace vw::inventory
