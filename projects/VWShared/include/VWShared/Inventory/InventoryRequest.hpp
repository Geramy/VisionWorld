#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Inventory/EntryId.hpp>
#include <VWShared/Inventory/EntryKind.hpp>
#include <VWShared/Inventory/GiftId.hpp>
#include <VWShared/Inventory/Rights.hpp>

#include <string>
#include <variant>
#include <vector>

namespace vw::inventory {

struct MakeFolder {
    [[nodiscard]] bool operator==(const MakeFolder&) const = default;

    EntryId folder{};
    std::string name{};
};

/// Something new that the player made, such as a note.
struct KeepItem {
    [[nodiscard]] bool operator==(const KeepItem&) const = default;

    EntryId folder{};
    EntryKind kind = EntryKind::Note;
    std::string name{};
    ByteBuffer content{};
};

/// The spot where the player stands, as the server knows it.
struct KeepThisPlace {
    [[nodiscard]] bool operator==(const KeepThisPlace&) const = default;

    EntryId folder{};
    std::string name{};
};

struct WriteItem {
    [[nodiscard]] bool operator==(const WriteItem&) const = default;

    EntryId item{};
    ByteBuffer content{};
};

struct RenameEntry {
    [[nodiscard]] bool operator==(const RenameEntry&) const = default;

    EntryId entry{};
    std::string name{};
};

struct MoveEntries {
    [[nodiscard]] bool operator==(const MoveEntries&) const = default;

    std::vector<EntryId> entries{};
    EntryId folder{};
};

struct CopyEntries {
    [[nodiscard]] bool operator==(const CopyEntries&) const = default;

    std::vector<EntryId> entries{};
    EntryId folder{};
};

/// What others may do with it once they have it from the player.
struct LetNextOwner {
    [[nodiscard]] bool operator==(const LetNextOwner&) const = default;

    std::vector<EntryId> entries{};
    Rights rights{};
};

struct ThrowAway {
    [[nodiscard]] bool operator==(const ThrowAway&) const = default;

    std::vector<EntryId> entries{};
};

struct RestoreEntries {
    [[nodiscard]] bool operator==(const RestoreEntries&) const = default;

    std::vector<EntryId> entries{};
};

/// For good, and only from the trash.
struct RemoveEntries {
    [[nodiscard]] bool operator==(const RemoveEntries&) const = default;

    std::vector<EntryId> entries{};
};

struct EmptyTrash {
    [[nodiscard]] bool operator==(const EmptyTrash&) const = default;
};

/// To a friend, who then says yes or no.
struct GiveEntries {
    [[nodiscard]] bool operator==(const GiveEntries&) const = default;

    std::vector<EntryId> entries{};
    PersonId to{};
};

struct AnswerGift {
    [[nodiscard]] bool operator==(const AnswerGift&) const = default;

    GiftId gift{};
    bool takes_it = false;
};

/// What someone wants to do with their things.
using InventoryRequest =
    std::variant<MakeFolder, KeepItem, KeepThisPlace, WriteItem, RenameEntry, MoveEntries,
                 CopyEntries, LetNextOwner, ThrowAway, RestoreEntries, RemoveEntries, EmptyTrash,
                 GiveEntries, AnswerGift>;

}  // namespace vw::inventory
