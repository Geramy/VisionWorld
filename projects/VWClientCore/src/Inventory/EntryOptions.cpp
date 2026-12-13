#include <VWClientCore/Inventory/EntryOptions.hpp>

#include <VWShared/Inventory/HomeFolders.hpp>

#include <algorithm>

namespace vw::client {
namespace {

using inventory::EntryKind;
using inventory::HomeFolders;
using inventory::Right;

bool works_for_many(EntryOption option) {
    switch (option) {
        case EntryOption::Move:
        case EntryOption::Copy:
        case EntryOption::Rights:
        case EntryOption::GiveAway:
        case EntryOption::ThrowAway:
        case EntryOption::Restore:
        case EntryOption::Remove:
            return true;
        default:
            return false;
    }
}

/// So far only these have something to show.
bool can_open(EntryKind kind) { return kind == EntryKind::Folder || kind == EntryKind::Note; }

}  // namespace

std::vector<EntryOption> EntryOptions::of(const inventory::Entry& entry, bool is_in_trash) {
    if (HomeFolders::find(entry.id) != nullptr) {
        return entry.id == HomeFolders::kTrash
                   ? std::vector{EntryOption::Open, EntryOption::EmptyTrash}
                   : std::vector{EntryOption::Open};
    }
    std::vector<EntryOption> options;
    if (can_open(entry.kind)) {
        options.push_back(EntryOption::Open);
    }
    if (is_in_trash) {
        options.insert(options.end(), {EntryOption::Restore, EntryOption::Remove});
        return options;
    }
    if (entry.kind == EntryKind::Place) {
        options.push_back(EntryOption::GoThere);
    }
    if (entry.kind == EntryKind::Thing) {
        options.push_back(EntryOption::PlaceIt);
    }
    options.insert(options.end(), {EntryOption::Rename, EntryOption::Move});
    if (entry.is_folder() || entry.allowed.include(Right::Copy)) {
        options.push_back(EntryOption::Copy);
    }
    options.push_back(EntryOption::Rights);
    if (entry.is_folder() || entry.allowed.include(Right::GiveAway)) {
        options.push_back(EntryOption::GiveAway);
    }
    options.push_back(EntryOption::ThrowAway);
    return options;
}

std::vector<EntryOption> EntryOptions::of(std::span<const inventory::Entry> entries,
                                          bool is_in_trash) {
    if (entries.empty()) {
        return {};
    }
    auto common = of(entries.front(), is_in_trash);
    std::erase_if(common, [](EntryOption option) { return !works_for_many(option); });
    for (const auto& entry : entries.subspan(1)) {
        const auto options = of(entry, is_in_trash);
        std::erase_if(common, [&](EntryOption option) {
            return std::ranges::find(options, option) == options.end();
        });
    }
    return common;
}

std::string_view EntryOptions::name_of(EntryOption option) {
    switch (option) {
        case EntryOption::Open:
            return "Open";
        case EntryOption::GoThere:
            return "Go there";
        case EntryOption::PlaceIt:
            return "Put it in front of me";
        case EntryOption::Rename:
            return "Rename";
        case EntryOption::Move:
            return "Move to";
        case EntryOption::Copy:
            return "Make a copy";
        case EntryOption::Rights:
            return "When I give it away";
        case EntryOption::GiveAway:
            return "Give to a friend";
        case EntryOption::ThrowAway:
            return "Move to trash";
        case EntryOption::Restore:
            return "Put back";
        case EntryOption::Remove:
            return "Delete for good";
        case EntryOption::EmptyTrash:
            return "Empty the trash";
    }
    return "";
}

}  // namespace vw::client
