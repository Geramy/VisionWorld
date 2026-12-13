#include <VWClient/Voice/VoiceTrialBridge.hpp>

#include <utility>

@implementation VWVoiceTrialButton {
    std::shared_ptr<vw::client::VoiceLink> _link;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::VoiceLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
        _link->wants_trial = VWVoiceTrialButton.isOffered &&
                             [NSUserDefaults.standardUserDefaults boolForKey:@"VoiceTrial"];
    }
    return self;
}

+ (BOOL)isOffered {
#ifdef VW_DEVELOPMENT
    return YES;
#else
    return NO;
#endif
}

- (void)press {
    _link->wants_trial = true;
}

@end
