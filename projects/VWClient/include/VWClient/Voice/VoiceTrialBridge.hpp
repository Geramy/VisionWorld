#pragma once

#import <VWClient/Voice/VoiceTrialButton.h>

#include <VWClient/Voice/VoiceLink.hpp>

#include <memory>

@interface VWVoiceTrialButton ()
- (instancetype)initWithLink:(std::shared_ptr<vw::client::VoiceLink>)link;
@end
