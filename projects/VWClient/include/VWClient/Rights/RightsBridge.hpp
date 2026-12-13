#pragma once

#import <VWClient/Rights/Rights.h>

#include <VWClientCore/Friends/FriendsLink.hpp>
#include <VWClientCore/Ownership/RightsLink.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWRights (Bridge)
- (instancetype)initWithLink:(std::shared_ptr<vw::client::RightsLink>)link
                     friends:(std::shared_ptr<vw::client::FriendsLink>)friends;
@end

NS_ASSUME_NONNULL_END
