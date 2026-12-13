#include <VWServer/Inventory/InventoryPages.hpp>

#include <VWInventory/Tree/NameSearch.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>
#include <VWShared/Packets/Inventory/VWInventoryPagePacket.hpp>

#include <algorithm>
#include <utility>
#include <variant>

namespace vw::server {

using inventory::EntryId;
using inventory::InventoryPage;
using packets::VWInventoryPagePacket;

std::optional<InventoryPage> InventoryPages::next(InventoryVisitor& visitor, TimePoint now) const {
    if (auto* open = std::get_if<inventory::OpenFolder>(&visitor.what)) {
        return in_folder(visitor, *open);
    }
    const auto* search = std::get_if<inventory::SearchFor>(&visitor.what);
    if (search == nullptr || !visitor.starts_over || now < visitor.next_search_at) {
        return std::nullopt;
    }
    visitor.next_search_at = now + kTimePerSearch;
    return found(visitor, search->text);
}

InventoryPage InventoryPages::found(InventoryVisitor& visitor, const std::string& text) const {
    visitor.starts_over = false;
    InventoryPage page{.look = visitor.look,
                       .version = ledger_.stamp().version,
                       .starts_over = true,
                       .is_complete = true,
                       .path = {},
                       .put = {},
                       .gone = {}};
    for (const auto id : inventory::NameSearch::find(ledger_.tree(), text, kMostFound)) {
        auto& one = page.put.emplace_back(shown(*ledger_.tree().find(id)));
        one.lies_in = ledger_.tree().name_of(one.entry.folder);
    }
    return page;
}

std::optional<InventoryPage> InventoryPages::in_folder(InventoryVisitor& visitor,
                                                       inventory::OpenFolder& open) const {
    const auto& tree = ledger_.tree();
    if (!tree.is_folder(open.folder)) {
        open.folder = inventory::kTop;
        visitor.starts_over = true;
    }
    InventoryPage page{.look = visitor.look,
                       .version = ledger_.stamp().version,
                       .starts_over = std::exchange(visitor.starts_over, false),
                       .is_complete = false,
                       .path = {},
                       .put = {},
                       .gone = {}};
    if (page.starts_over) {
        visitor.sent_to = {};
        visitor.is_complete = false;
        visitor.changed.clear();
        for (const auto id : tree.path_to(open.folder)) {
            page.path.push_back({.folder = id, .name = tree.name_of(id)});
        }
        if (open.folder == inventory::kTop) {
            for (const auto& home : inventory::HomeFolders::kAll) {
                page.put.push_back(shown({.id = home.id,
                                          .name = std::string{home.name},
                                          .maker = ledger_.owner()}));
            }
        }
    }
    if (visitor.is_complete && visitor.changed.empty()) {
        return std::nullopt;
    }
    add_changes(visitor, open.folder, page);
    add_unsent(visitor, open.folder, page);
    page.is_complete = visitor.is_complete && visitor.changed.empty();
    return page;
}

void InventoryPages::add_changes(InventoryVisitor& visitor, EntryId folder,
                                 InventoryPage& page) const {
    auto& changed = visitor.changed;
    while (!changed.empty() && page.put.size() < VWInventoryPagePacket::kMaxPut &&
           page.gone.size() < VWInventoryPagePacket::kMaxGone) {
        const auto id = *changed.begin();
        changed.erase(changed.begin());
        const auto* entry = ledger_.tree().find(id);
        if (entry == nullptr || entry->folder != folder) {
            page.gone.push_back(id);
        } else if (visitor.is_complete || id <= visitor.sent_to) {
            page.put.push_back(shown(*entry));
        }
    }
}

void InventoryPages::add_unsent(InventoryVisitor& visitor, EntryId folder,
                                InventoryPage& page) const {
    if (visitor.is_complete) {
        return;
    }
    const auto& children = ledger_.tree().children_of(folder);
    auto next = children.upper_bound(visitor.sent_to);
    for (; next != children.end() && page.put.size() < VWInventoryPagePacket::kMaxPut; ++next) {
        page.put.push_back(shown(*ledger_.tree().find(*next)));
        visitor.sent_to = *next;
    }
    visitor.is_complete = next == children.end();
}

void InventoryPages::note(InventoryVisitor& visitor,
                          const inventory::RequestSettled& settled) const {
    if (!settled.outcome) {
        return;
    }
    const auto* open = std::get_if<inventory::OpenFolder>(&visitor.what);
    if (open == nullptr) {
        visitor.starts_over = true;
        return;
    }
    const auto& entries = (*settled.outcome)->edits.entries;
    const auto path = ledger_.tree().path_to(open->folder);
    const auto was_here = std::ranges::find(settled.left, open->folder) != settled.left.end();
    for (const auto& entry : entries.put) {
        if (std::ranges::find(path, entry.id) != path.end()) {
            // The way to this folder has another name now, or leads elsewhere.
            visitor.starts_over = true;
        }
        if (was_here || entry.folder == open->folder) {
            visitor.changed.insert(entry.id);
        }
    }
    if (was_here) {
        visitor.changed.insert(entries.gone.begin(), entries.gone.end());
    }
}

inventory::ShownEntry InventoryPages::shown(const inventory::Entry& entry) const {
    inventory::ShownEntry one{.entry = entry, .maker = {}, .lies_in = {}};
    one.entry.content.reset();
    one.entry.thrown_from.reset();
    if (entry.maker != ledger_.owner()) {
        one.maker = name_of(entry.maker);
    }
    return one;
}

std::string InventoryPages::name_of(PersonId person) const {
    const auto* known = people_.people().find(person);
    return known == nullptr ? std::string{} : known->name;
}

std::vector<inventory::ShownGift> InventoryPages::gifts() const {
    std::vector<inventory::ShownGift> all;
    for (const auto& gift : ledger_.gifts()) {
        if (!gift.is_back && !gift.entries.empty()) {
            all.push_back({.id = gift.id,
                           .giver = gift.giver,
                           .giver_name = name_of(gift.giver),
                           .kind = gift.entries.front().kind,
                           .name = gift.entries.front().name,
                           .count = static_cast<std::uint32_t>(gift.entries.size())});
        }
    }
    return all;
}

}  // namespace vw::server
