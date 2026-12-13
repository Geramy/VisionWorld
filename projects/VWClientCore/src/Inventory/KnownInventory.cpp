#include <VWClientCore/Inventory/KnownInventory.hpp>

namespace vw::client {

packets::VWInventoryLookPacket KnownInventory::look_at(const inventory::InventoryLook& what) {
    wanted_ = what;
    if (std::holds_alternative<inventory::LookAway>(what)) {
        shown_ = what;
        path_.clear();
        entries_.clear();
        is_complete_ = false;
        ++changes_;
    }
    return {++looks_, what};
}

void KnownInventory::operator()(const packets::VWInventoryPagePacket& packet) {
    const auto& page = packet.page();
    if (page.look != looks_) {
        return;
    }
    if (page.starts_over) {
        shown_ = wanted_;
        path_ = page.path;
        entries_.clear();
    }
    for (const auto& one : page.put) {
        entries_.insert_or_assign(one.entry.id, one);
    }
    for (const auto id : page.gone) {
        entries_.erase(id);
    }
    version_ = page.version;
    is_complete_ = page.is_complete;
    ++changes_;
}

InventoryView KnownInventory::view() const {
    InventoryView view;
    view.what = shown_;
    view.path = path_;
    view.entries.reserve(entries_.size());
    for (const auto& [id, entry] : entries_) {
        view.entries.push_back(entry);
    }
    view.is_complete = is_complete_;
    view.version = version_;
    view.gifts = gifts_;
    return view;
}

}  // namespace vw::client
