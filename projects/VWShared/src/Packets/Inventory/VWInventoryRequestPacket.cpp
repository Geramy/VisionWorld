#include <VWShared/Packets/Inventory/VWInventoryRequestPacket.hpp>

#include <VWSchemas/inventory/InventoryRequest_generated.h>
#include <VWShared/Inventory/SmallContent.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <variant>

namespace vw::packets {
namespace {

namespace in = inventory;
using Deed = std::optional<in::InventoryRequest>;
using Ids = flatbuffers::Vector<std::uint64_t>;
using Bytes = flatbuffers::Vector<std::uint8_t>;

bool is_fine(const Ids& ids) {
    return ids.size() <= VWInventoryRequestPacket::kMaxEntries && are_aligned(&ids);
}
bool is_small(const Bytes& bytes) { return bytes.size() <= in::SmallContent::kMaxBytes; }

std::vector<in::EntryId> read(const Ids& ids) {
    std::vector<in::EntryId> entries;
    entries.reserve(ids.size());
    for (const auto id : ids) {
        entries.push_back(in::EntryId{id});
    }
    return entries;
}

ByteBuffer read(const Bytes& bytes) {
    const auto view = std::as_bytes(std::span{bytes.data(), bytes.size()});
    return {view.begin(), view.end()};
}

/// For the deeds that only name entries.
template <typename Made>
Deed named(const Ids& ids) {
    return is_fine(ids) ? Deed{Made{.entries = read(ids)}} : std::nullopt;
}

Deed read_keep(const wire::KeepItem& keep) {
    if (keep.kind() > static_cast<std::uint8_t>(in::kLastEntryKind) || !is_small(*keep.content())) {
        return std::nullopt;
    }
    return in::KeepItem{.folder = in::EntryId{keep.folder()},
                        .kind = in::EntryKind{keep.kind()},
                        .name = keep.name()->str(),
                        .content = read(*keep.content())};
}

Deed read_let(const wire::LetNextOwner& let) {
    if (!is_fine(*let.entries()) || let.rights() > in::Rights::all().bits()) {
        return std::nullopt;
    }
    return in::LetNextOwner{.entries = read(*let.entries()),
                            .rights = in::Rights::from_bits(let.rights())};
}

Deed read(const wire::InventoryRequest& request) {
    switch (request.deed_type()) {
        case wire::InventoryDeed::MakeFolder: {
            const auto& make = *request.deed_as_MakeFolder();
            return in::MakeFolder{in::EntryId{make.folder()}, make.name()->str()};
        }
        case wire::InventoryDeed::KeepItem:
            return read_keep(*request.deed_as_KeepItem());
        case wire::InventoryDeed::KeepThisPlace: {
            const auto& keep = *request.deed_as_KeepThisPlace();
            return in::KeepThisPlace{in::EntryId{keep.folder()}, keep.name()->str()};
        }
        case wire::InventoryDeed::WriteItem: {
            const auto& write = *request.deed_as_WriteItem();
            return is_small(*write.content())
                       ? Deed{in::WriteItem{in::EntryId{write.item()}, read(*write.content())}}
                       : std::nullopt;
        }
        case wire::InventoryDeed::RenameEntry: {
            const auto& rename = *request.deed_as_RenameEntry();
            return in::RenameEntry{in::EntryId{rename.entry()}, rename.name()->str()};
        }
        case wire::InventoryDeed::MoveEntries: {
            const auto& move = *request.deed_as_MoveEntries();
            return is_fine(*move.entries()) ? Deed{in::MoveEntries{read(*move.entries()),
                                                                   in::EntryId{move.folder()}}}
                                            : std::nullopt;
        }
        case wire::InventoryDeed::CopyEntries: {
            const auto& copy = *request.deed_as_CopyEntries();
            return is_fine(*copy.entries()) ? Deed{in::CopyEntries{read(*copy.entries()),
                                                                   in::EntryId{copy.folder()}}}
                                            : std::nullopt;
        }
        case wire::InventoryDeed::LetNextOwner:
            return read_let(*request.deed_as_LetNextOwner());
        case wire::InventoryDeed::ThrowAway:
            return named<in::ThrowAway>(*request.deed_as_ThrowAway()->entries());
        case wire::InventoryDeed::RestoreEntries:
            return named<in::RestoreEntries>(*request.deed_as_RestoreEntries()->entries());
        case wire::InventoryDeed::RemoveEntries:
            return named<in::RemoveEntries>(*request.deed_as_RemoveEntries()->entries());
        case wire::InventoryDeed::EmptyTrash:
            return in::EmptyTrash{};
        case wire::InventoryDeed::GiveEntries: {
            const auto& give = *request.deed_as_GiveEntries();
            return is_fine(*give.entries())
                       ? Deed{in::GiveEntries{read(*give.entries()), PersonId{give.person()}}}
                       : std::nullopt;
        }
        case wire::InventoryDeed::AnswerGift: {
            const auto& answer = *request.deed_as_AnswerGift();
            return in::AnswerGift{in::GiftId{answer.gift()}, answer.takes_it()};
        }
        default:
            return std::nullopt;
    }
}

struct Writer {
    template <typename Table>
    [[nodiscard]] auto finish(flatbuffers::Offset<Table> deed) const {
        return wire::CreateInventoryRequest(
            builder, request, wire::InventoryDeedTraits<Table>::enum_value, deed.Union());
    }
    [[nodiscard]] auto text(const std::string& name) const { return builder.CreateString(name); }
    [[nodiscard]] auto bytes(const ByteBuffer& content) const {
        return builder.CreateVector(reinterpret_cast<const std::uint8_t*>(content.data()),
                                    content.size());
    }
    [[nodiscard]] auto ids(const std::vector<in::EntryId>& entries) const {
        return builder.CreateVector(reinterpret_cast<const std::uint64_t*>(entries.data()),
                                    entries.size());
    }
    [[nodiscard]] static std::uint64_t number(in::EntryId id) {
        return static_cast<std::uint64_t>(id);
    }

    auto operator()(const in::MakeFolder& make) const {
        return finish(wire::CreateMakeFolder(builder, number(make.folder), text(make.name)));
    }
    auto operator()(const in::KeepItem& keep) const {
        const auto name = text(keep.name);
        const auto content = bytes(keep.content);
        return finish(wire::CreateKeepItem(builder, number(keep.folder),
                                           static_cast<std::uint8_t>(keep.kind), name, content));
    }
    auto operator()(const in::KeepThisPlace& keep) const {
        return finish(wire::CreateKeepThisPlace(builder, number(keep.folder), text(keep.name)));
    }
    auto operator()(const in::WriteItem& write) const {
        return finish(wire::CreateWriteItem(builder, number(write.item), bytes(write.content)));
    }
    auto operator()(const in::RenameEntry& rename) const {
        return finish(wire::CreateRenameEntry(builder, number(rename.entry), text(rename.name)));
    }
    auto operator()(const in::MoveEntries& move) const {
        return finish(wire::CreateMoveEntries(builder, ids(move.entries), number(move.folder)));
    }
    auto operator()(const in::CopyEntries& copy) const {
        return finish(wire::CreateCopyEntries(builder, ids(copy.entries), number(copy.folder)));
    }
    auto operator()(const in::LetNextOwner& let) const {
        return finish(wire::CreateLetNextOwner(builder, ids(let.entries), let.rights.bits()));
    }
    auto operator()(const in::ThrowAway& away) const {
        return finish(wire::CreateThrowAway(builder, ids(away.entries)));
    }
    auto operator()(const in::RestoreEntries& restore) const {
        return finish(wire::CreateRestoreEntries(builder, ids(restore.entries)));
    }
    auto operator()(const in::RemoveEntries& remove) const {
        return finish(wire::CreateRemoveEntries(builder, ids(remove.entries)));
    }
    auto operator()(const in::EmptyTrash&) const {
        return finish(wire::CreateEmptyTrash(builder));
    }
    auto operator()(const in::GiveEntries& give) const {
        return finish(wire::CreateGiveEntries(builder, ids(give.entries),
                                              static_cast<std::uint64_t>(give.to)));
    }
    auto operator()(const in::AnswerGift& answer) const {
        return finish(wire::CreateAnswerGift(builder, static_cast<std::uint64_t>(answer.gift),
                                             answer.takes_it));
    }

    flatbuffers::FlatBufferBuilder& builder;
    std::uint32_t request;
};

}  // namespace

bool VWInventoryRequestPacket::can_carry(const inventory::InventoryRequest& deed) {
    return std::visit([](const auto& one) {
        auto fits = true;
        if constexpr (requires { one.entries; }) {
            fits = one.entries.size() <= kMaxEntries;
        }
        if constexpr (requires { one.content; }) {
            fits = one.content.size() <= in::SmallContent::kMaxBytes;
        }
        if constexpr (requires { one.name; }) {
            fits = fits && one.name.size() <= in::SmallContent::kMaxBytes;
        }
        return fits;
    }, deed);
}

std::optional<VWInventoryRequestPacket> VWInventoryRequestPacket::do_parse(ByteView payload) {
    const auto request = TablePayload<wire::InventoryRequest>::parse(payload);
    auto deed = request ? read(request->table()) : std::nullopt;
    return deed ? std::optional{VWInventoryRequestPacket{request->table().request(),
                                                         *std::move(deed)}}
                : std::nullopt;
}

void VWInventoryRequestPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto root = std::visit(Writer{builder, request_}, deed_);
    TablePayload<wire::InventoryRequest>::append(builder, root, out);
}

}  // namespace vw::packets
