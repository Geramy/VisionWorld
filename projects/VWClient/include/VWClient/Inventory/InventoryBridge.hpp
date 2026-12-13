#pragma once

#import <VWClient/Inventory/Inventory.h>

#include <VWClientCore/Inventory/InventoryLink.hpp>
#include <VWShared/Inventory/InventoryPage.hpp>

#include <memory>

namespace vw::client {
struct Visit;
}

NS_ASSUME_NONNULL_BEGIN

@interface VWEntry (Bridge)
- (instancetype)initWithEntry:(const vw::inventory::ShownEntry&)shown inTrash:(BOOL)isInTrash;
/// As the server tells it.
- (const vw::inventory::Entry&)entry;
@end

@interface VWInventoryView (Bridge)
- (instancetype)initWithView:(vw::client::InventoryLink::View)view sort:(VWEntrySort)sort;
- (BOOL)shows:(const vw::client::InventoryLink::View&)view sort:(VWEntrySort)sort;
@end

@interface VWInventory (Bridge)
- (instancetype)initWithVisit:(std::shared_ptr<vw::client::Visit>)visit;
@end

NS_ASSUME_NONNULL_END
