#pragma once

#import <VWClient/Friends/Friends.h>

#include <VWClientCore/Friends/FriendsLink.hpp>
#include <VWClientCore/World/TravelLink.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWFriends (Bridge)
- (instancetype)initWithLink:(std::shared_ptr<vw::client::FriendsLink>)link
                     travels:(std::shared_ptr<vw::client::TravelLink>)travels;
@end

NS_ASSUME_NONNULL_END
