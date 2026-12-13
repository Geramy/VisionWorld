#include <VWClient/Inventory/InventoryBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClientCore/Inventory/EntryOptions.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>

#include <string>

namespace {

namespace in = vw::inventory;
using Option = vw::client::EntryOption;

static_assert(static_cast<int>(in::kLastEntryKind) == VWEntryKindScan &&
              static_cast<int>(in::EntryKind::Note) == VWEntryKindNote &&
              static_cast<int>(in::EntryKind::Place) == VWEntryKindPlace);
static_assert(static_cast<int>(Option::Rights) == VWEntryOptionRights &&
              static_cast<int>(Option::EmptyTrash) == VWEntryOptionEmptyTrash);
static_assert(in::Rights{in::Right::Copy}.bits() == VWEntryRightsCopy &&
              in::Rights{in::Right::Change}.bits() == VWEntryRightsChange &&
              in::Rights{in::Right::GiveAway}.bits() == VWEntryRightsGiveAway);

NSString* text_or_nil(const std::string& text) {
    return text.empty() ? nil : vw::client::app_text(text);
}

}  // namespace

NSString* VWNameOfEntryOption(VWEntryOption option) {
    return vw::client::app_text(
        std::string{vw::client::EntryOptions::name_of(static_cast<Option>(option))});
}

@implementation VWEntry {
    in::Entry _entry;
}

- (instancetype)initWithEntry:(const in::ShownEntry&)shown inTrash:(BOOL)isInTrash {
    if (self = [super init]) {
        _entry = shown.entry;
        _number = static_cast<VWEntryNumber>(_entry.id);
        _kind = static_cast<VWEntryKind>(_entry.kind);
        _name = vw::client::app_text(_entry.name);
        _isHome = in::HomeFolders::find(_entry.id) != nullptr;
        _changedAt = _isHome ? nil
                             : [NSDate dateWithTimeIntervalSince1970:static_cast<double>(
                                                                         _entry.changed_at
                                                                             .time_since_epoch()
                                                                             .count())];
        _maker = text_or_nil(shown.maker);
        _liesIn = text_or_nil(shown.lies_in);
        _allowed = _entry.allowed.bits();
        _nextOwner = _entry.next_owner.bits();
        NSMutableArray* options = [NSMutableArray array];
        for (const auto option : vw::client::EntryOptions::of(_entry, isInTrash)) {
            [options addObject:@(static_cast<NSInteger>(option))];
        }
        _options = options;
    }
    return self;
}

- (const in::Entry&)entry {
    return _entry;
}

@end
