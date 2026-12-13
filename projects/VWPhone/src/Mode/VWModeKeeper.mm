#import <VWPhone/Mode/VWModeKeeper.h>

#include <VWPairing/Mode/ModeChooser.hpp>

using vw::pairing::PhoneMode;

static_assert(static_cast<int>(PhoneMode::Looking) == VWPhoneModeLooking &&
              static_cast<int>(PhoneMode::Player) == VWPhoneModePlayer &&
              static_cast<int>(PhoneMode::Companion) == VWPhoneModeCompanion);
namespace {

double now() {
    return NSProcessInfo.processInfo.systemUptime;
}

}  // namespace

@implementation VWModeKeeper {
    vw::pairing::ModeChooser _chooser;
    VWPairingEnd _lastEnd;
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

- (BOOL)offersToPair {
    return _chooser.offers_to_pair();
}

- (BOOL)explainsPermission {
    return _chooser.explains_permission();
}

- (void)see:(VWMyGlassesNews*)news {
    using vw::pairing::Glasses;
    using vw::pairing::NetworkPermission;
    _chooser.see(static_cast<Glasses>(news.seen), now());
    if (news.end == VWPairingEndPaired && _lastEnd != VWPairingEndPaired) {
        _chooser.pair(now());
    }
    _lastEnd = news.end;
    _chooser.permit(news.mayLook ? NetworkPermission::Granted : NetworkPermission::Refused);
}

- (void)advance {
    _chooser.advance(now());
}

- (void)hold:(BOOL)isBusy {
    _chooser.hold(isBusy, now());
}

- (void)play {
    _chooser.play();
}

- (void)decline {
    _chooser.decline();
}

@end
