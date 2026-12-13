#import <VWPhone/Mode/VWModeKeeper.h>

#include <VWPairing/Mode/ModeChooser.hpp>

using vw::pairing::PhoneMode;
using vw::pairing::PhoneOffer;

static_assert(static_cast<int>(PhoneMode::Looking) == VWPhoneModeLooking &&
              static_cast<int>(PhoneMode::Player) == VWPhoneModePlayer &&
              static_cast<int>(PhoneMode::Companion) == VWPhoneModeCompanion);
static_assert(static_cast<int>(PhoneOffer::None) == VWPhoneOfferNone &&
              static_cast<int>(PhoneOffer::PairGlasses) == VWPhoneOfferPairGlasses &&
              static_cast<int>(PhoneOffer::ContinueOnGlasses) == VWPhoneOfferContinueOnGlasses &&
              static_cast<int>(PhoneOffer::ContinueOnPhone) == VWPhoneOfferContinueOnPhone);

namespace {

double now() {
    return NSProcessInfo.processInfo.systemUptime;
}

}  // namespace

@implementation VWModeKeeper {
    vw::pairing::ModeChooser _chooser;
}

- (instancetype)init {
    if (self = [super init]) {
        _chooser = vw::pairing::ModeChooser{now()};
    }
    return self;
}

- (VWPhoneMode)mode {
    return static_cast<VWPhoneMode>(_chooser.mode());
}

- (VWPhoneOffer)offer {
    return static_cast<VWPhoneOffer>(_chooser.offer());
}

- (BOOL)explainsPermission {
    return _chooser.explains_permission();
}

- (void)see:(VWMyGlassesNews*)news {
    using vw::pairing::Glasses;
    using vw::pairing::NetworkPermission;
    _chooser.see(static_cast<Glasses>(news.seen), now());
    _chooser.permit(news.mayLook ? NetworkPermission::Granted : NetworkPermission::Refused);
}

- (void)advance {
    _chooser.advance(now());
}

- (void)choose:(VWPhoneMode)mode {
    _chooser.choose(static_cast<PhoneMode>(mode));
}

- (void)accept {
    _chooser.accept();
}

- (void)decline {
    _chooser.decline();
}

@end
