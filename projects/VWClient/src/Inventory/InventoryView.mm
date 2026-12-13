#include <VWClient/Inventory/InventoryBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClientCore/Inventory/EntryOptions.hpp>
#include <VWClientCore/Inventory/EntryOrder.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>

#include <utility>
#include <vector>

static_assert(static_cast<int>(vw::client::EntryOrder::By::Newest) == VWEntrySortNewest &&
              static_cast<int>(vw::client::EntryOrder::By::Kind) == VWEntrySortKind);

@implementation VWFolderStep

- (instancetype)initWithStep:(const vw::inventory::FolderStep&)step {
    if (self = [super init]) {
        _number = static_cast<VWEntryNumber>(step.folder);
        _name = vw::client::app_text(step.name);
    }
    return self;
}

@end

@implementation VWGift

- (instancetype)initWithGift:(const vw::inventory::ShownGift&)gift {
    if (self = [super init]) {
        _number = static_cast<uint64_t>(gift.id);
        _giver = vw::client::app_text(gift.giver_name);
        _kind = static_cast<VWEntryKind>(gift.kind);
        _name = vw::client::app_text(gift.name);
        _count = gift.count;
    }
    return self;
}

@end

@implementation VWInventoryView {
    vw::client::InventoryLink::View _view;
    VWEntrySort _sort;
}

- (instancetype)initWithView:(vw::client::InventoryLink::View)view sort:(VWEntrySort)sort {
    if (self = [super init]) {
        _view = std::move(view);
        _sort = sort;
        _isConnected = _view->is_connected;
        _isGuest = _view->is_guest;
        _isComplete = _view->is_complete;
        _isSearch = _view->is_search();
        _isInTrash = !_view->path.empty() &&
                     _view->path.front().folder == vw::inventory::HomeFolders::kTrash;
        NSMutableArray* path = [NSMutableArray array];
        for (const auto& step : _view->path) {
            [path addObject:[[VWFolderStep alloc] initWithStep:step]];
        }
        _path = path;
        NSMutableArray* gifts = [NSMutableArray array];
        for (const auto& gift : _view->gifts) {
            [gifts addObject:[[VWGift alloc] initWithGift:gift]];
        }
        _gifts = gifts;
        auto sorted = _view->entries;
        vw::client::EntryOrder::sort(sorted, static_cast<vw::client::EntryOrder::By>(sort));
        NSMutableArray* entries = [NSMutableArray arrayWithCapacity:sorted.size()];
        for (const auto& shown : sorted) {
            [entries addObject:[[VWEntry alloc] initWithEntry:shown inTrash:_isInTrash]];
        }
        _entries = entries;
    }
    return self;
}

- (BOOL)shows:(const vw::client::InventoryLink::View&)view sort:(VWEntrySort)sort {
    return _view == view && _sort == sort;
}

- (NSArray<NSNumber*>*)optionsForEntries:(NSSet<NSNumber*>*)numbers {
    std::vector<vw::inventory::Entry> chosen;
    for (VWEntry* entry in _entries) {
        if ([numbers containsObject:@(entry.number)]) {
            chosen.push_back([entry entry]);
        }
    }
    NSMutableArray* options = [NSMutableArray array];
    for (const auto option : vw::client::EntryOptions::of(chosen, _isInTrash)) {
        [options addObject:@(static_cast<NSInteger>(option))];
    }
    return options;
}

@end
