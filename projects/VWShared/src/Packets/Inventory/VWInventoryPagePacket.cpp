#include <VWShared/Packets/Inventory/VWInventoryPagePacket.hpp>

#include <VWSchemas/inventory/InventoryPage_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <chrono>

namespace vw::packets {
namespace {

using inventory::EntryId;
using inventory::EntryKind;
using inventory::Rights;
using inventory::ShownEntry;

std::string text_of(const flatbuffers::String* text) {
    return text == nullptr ? std::string{} : text->str();
}

land::Time time_of(std::int64_t seconds) { return land::Time{std::chrono::seconds{seconds}}; }

std::size_t size_of(const auto* rows) { return rows == nullptr ? 0 : rows->size(); }

std::optional<ShownEntry> read(const wire::InventoryEntry& row) {
    if (row.kind() > static_cast<std::uint8_t>(inventory::kLastEntryKind)) {
        return std::nullopt;
    }
    return ShownEntry{.entry = {.id = EntryId{row.id()},
                                .folder = EntryId{row.folder()},
                                .kind = EntryKind{row.kind()},
                                .name = row.name()->str(),
                                .made_at = time_of(row.made_at()),
                                .changed_at = time_of(row.changed_at()),
                                .maker = PersonId{row.maker()},
                                .allowed = Rights::from_bits(row.allowed()),
                                .next_owner = Rights::from_bits(row.next_owner())},
                      .maker = text_of(row.maker_name()),
                      .lies_in = text_of(row.lies_in())};
}

auto write(flatbuffers::FlatBufferBuilder& builder, const ShownEntry& shown) {
    const auto& entry = shown.entry;
    const auto optional = [&](const std::string& text) {
        return text.empty() ? flatbuffers::Offset<flatbuffers::String>{} : builder.CreateString(text);
    };
    const auto name = builder.CreateString(entry.name);
    const auto maker = optional(shown.maker);
    const auto lies_in = optional(shown.lies_in);
    return wire::CreateInventoryEntry(
        builder, static_cast<std::uint64_t>(entry.id), static_cast<std::uint64_t>(entry.folder),
        static_cast<std::uint8_t>(entry.kind), entry.allowed.bits(), entry.next_owner.bits(), name,
        entry.made_at.time_since_epoch().count(), entry.changed_at.time_since_epoch().count(),
        static_cast<std::uint64_t>(entry.maker), maker, lies_in);
}

}  // namespace

std::optional<VWInventoryPagePacket> VWInventoryPagePacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::InventoryPage>::parse(payload);
    if (!parsed || size_of(parsed->table().put()) > kMaxPut ||
        size_of(parsed->table().gone()) > kMaxGone || size_of(parsed->table().path()) > kMaxSteps ||
        !are_aligned(parsed->table().gone())) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    inventory::InventoryPage page{.look = table.look(),
                                  .version = table.version(),
                                  .starts_over = table.starts_over(),
                                  .is_complete = table.is_complete(),
                                  .path = {},
                                  .put = {},
                                  .gone = {}};
    if (table.path() != nullptr) {
        for (const auto* step : *table.path()) {
            page.path.push_back({.folder = EntryId{step->folder()}, .name = step->name()->str()});
        }
    }
    if (table.put() != nullptr) {
        for (const auto* row : *table.put()) {
            auto entry = read(*row);
            if (!entry) {
                return std::nullopt;
            }
            page.put.push_back(*std::move(entry));
        }
    }
    if (table.gone() != nullptr) {
        for (const auto id : *table.gone()) {
            page.gone.push_back(EntryId{id});
        }
    }
    return VWInventoryPagePacket{std::move(page)};
}

void VWInventoryPagePacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<flatbuffers::Offset<wire::FolderStep>> path;
    for (const auto& step : page_.path) {
        path.push_back(wire::CreateFolderStep(builder, static_cast<std::uint64_t>(step.folder),
                                              builder.CreateString(step.name)));
    }
    std::vector<flatbuffers::Offset<wire::InventoryEntry>> put;
    for (const auto& entry : page_.put) {
        put.push_back(write(builder, entry));
    }
    const auto steps = builder.CreateVector(path);
    const auto rows = builder.CreateVector(put);
    const auto gone = builder.CreateVector(
        reinterpret_cast<const std::uint64_t*>(page_.gone.data()), page_.gone.size());
    const auto root = wire::CreateInventoryPage(builder, page_.look, page_.version,
                                                page_.starts_over, page_.is_complete, steps, rows,
                                                gone);
    TablePayload<wire::InventoryPage>::append(builder, root, out);
}

}  // namespace vw::packets
