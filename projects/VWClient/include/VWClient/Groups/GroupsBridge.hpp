#pragma once

#import <VWClient/Groups/Groups.h>

#include <VWClientCore/Friends/FriendsLink.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWGroups (Bridge)
- (instancetype)initWithLink:(std::shared_ptr<vw::client::FriendsLink>)link;
@end

NS_ASSUME_NONNULL_END
