#pragma once

#import <VWClient/Chat/Chat.h>

#include <VWClientCore/Chat/ChatLink.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWChat (Bridge)
/// Mutes whom the player muted before.
- (instancetype)initWithLink:(std::shared_ptr<vw::client::ChatLink>)link;
@end

NS_ASSUME_NONNULL_END
