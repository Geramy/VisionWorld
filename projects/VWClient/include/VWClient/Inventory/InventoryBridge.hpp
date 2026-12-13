#pragma once

#import <VWClient/Inventory/Inventory.h>

#include <VWClientCore/Inventory/InventoryLink.hpp>
#include <VWClientCore/World/TravelLink.hpp>
#include <VWShared/Inventory/InventoryPage.hpp>

#include <memory>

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
- (instancetype)initWithLink:(std::shared_ptr<vw::client::InventoryLink>)link
                     travels:(std::shared_ptr<vw::client::TravelLink>)travels;
@end

NS_ASSUME_NONNULL_END
