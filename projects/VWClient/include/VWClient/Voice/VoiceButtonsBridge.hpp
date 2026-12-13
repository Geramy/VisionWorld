#pragma once

#import <VWClient/Voice/VoiceButtons.h>

#include <VWClient/Voice/VoiceLink.hpp>

#include <memory>

@interface VWVoiceButtons ()
- (instancetype)initWithLink:(std::shared_ptr<vw::client::VoiceLink>)link;
@end
