#pragma once

#import <VWClient/Look/AvatarEditor.h>

#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/Look/LookLink.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWAvatarEditor (Bridge)
- (instancetype)initWithRoom:(std::shared_ptr<vw::client::DressingRoom>)room
                       looks:(std::shared_ptr<vw::client::LookLink>)looks;
@end

NS_ASSUME_NONNULL_END
