#pragma once

#import <VWClient/Look/AvatarEditor.h>

#include <VWClientCore/Look/DressingRoom.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWAvatarEditor (Bridge)
- (instancetype)initWithRoom:(std::shared_ptr<vw::client::DressingRoom>)room;
@end

NS_ASSUME_NONNULL_END
