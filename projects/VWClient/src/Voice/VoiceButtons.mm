#include <VWClient/Voice/VoiceButtonsBridge.hpp>

#include <utility>

@implementation VWVoiceButtons {
    std::shared_ptr<vw::client::VoiceLink> _link;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::VoiceLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
        _link->wants_trial = VWVoiceButtons.offersTrial &&
                             [NSUserDefaults.standardUserDefaults boolForKey:@"VoiceTrial"];
    }
    return self;
}

+ (BOOL)offersTrial {
#ifdef VW_DEVELOPMENT
    return YES;
#else
    return NO;
#endif
}

- (void)pressMicrophone {
    _link->was_pressed = true;
}

- (nullable NSString*)takeNotice {
    const auto words = _link->notices.take();
    return words ? @(words->c_str()) : nil;
}

- (void)pressTrial {
    _link->wants_trial = true;
}

@end
