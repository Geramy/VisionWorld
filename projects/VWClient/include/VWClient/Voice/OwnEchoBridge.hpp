#pragma once

#import <VWClient/Voice/OwnEchoButton.h>

#include <VWClient/Voice/VoiceLink.hpp>

#include <memory>

@interface VWOwnEcho ()
- (instancetype)initWithLink:(std::shared_ptr<vw::client::VoiceLink>)link;
@end
