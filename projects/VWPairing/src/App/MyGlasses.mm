#import <VWPairing/App/MyGlasses.h>

#import "MakePairedDevice.h"
#include "OwnStore.hpp"

#include <VWPairing/Service/PhoneService.hpp>
#include <VWPairing/Service/ServiceThread.hpp>

#import <TargetConditionals.h>
#if TARGET_OS_IOS
#import <UIKit/UIKit.h>
#endif

namespace {

using vw::pairing::DeviceKind;
using vw::pairing::Glasses;
using vw::pairing::PhoneRefusal;
using Service = vw::pairing::PhoneService<vw::pairing::SystemCrypto, vw::pairing::PairKeychain>;

static_assert(static_cast<int>(Glasses::None) == VWGlassesSeenNone &&
              static_cast<int>(Glasses::Unpaired) == VWGlassesSeenUnpaired &&
              static_cast<int>(Glasses::Own) == VWGlassesSeenOwn);
static_assert(static_cast<int>(PhoneRefusal::None) == VWPairingRefusalNone &&
              static_cast<int>(PhoneRefusal::NoGlasses) == VWPairingRefusalNoGlasses &&
              static_cast<int>(PhoneRefusal::SeveralGlasses) == VWPairingRefusalSeveralGlasses &&
              static_cast<int>(PhoneRefusal::NoAnswer) == VWPairingRefusalNoAnswer &&
              static_cast<int>(PhoneRefusal::TooManyTries) == VWPairingRefusalTooManyTries);

DeviceKind own_kind() {
#if TARGET_OS_IOS
    return UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPad ? DeviceKind::Tablet
                                                                                : DeviceKind::Phone;
#else
    return DeviceKind::Computer;
#endif
}

VWPairingStep step_of(const Service::News& news) {
    return news.asks_for_number ? VWPairingStepAsksForNumber
           : news.waits_for_yes ? VWPairingStepWaitsForYes
           : news.is_pairing    ? VWPairingStepWaiting
                                : VWPairingStepNone;
}

}  // namespace

@implementation VWMyGlassesNews

- (instancetype)initWithNews:(const Service::News&)news {
    if (self = [super init]) {
        _mayLook = news.may_look;
        _seen = static_cast<VWGlassesSeen>(news.sighting);
        _step = step_of(news);
        _refusal = static_cast<VWPairingRefusal>(news.refusal);
        _end = vw::pairing::end_for_app(news.end);
        _wrongNumbers = news.wrong_numbers;
        _isRefused = news.is_refused;
        NSMutableArray<VWPairedDevice*>* glasses = [NSMutableArray array];
        for (const auto& pair : news.pairs) {
            [glasses addObject:vw::pairing::make_paired_device(pair, news.connected == pair.keys.name)];
        }
        _glasses = glasses;
    }
    return self;
}

@end

@implementation VWMyGlasses {
    std::unique_ptr<vw::pairing::ServiceThread<Service>> _service;
}

- (instancetype)init {
    if (self = [super init]) {
        const auto kind = own_kind();
        _service = std::make_unique<vw::pairing::ServiceThread<Service>>([kind] {
            return std::make_unique<Service>(vw::pairing::system_crypto(), vw::pairing::own_store(), kind);
        });
    }
    return self;
}

- (VWMyGlassesNews*)news {
    return [[VWMyGlassesNews alloc] initWithNews:_service->news()];
}

- (void)openPage {
    _service->ask([](Service& service, double) { service.open_page(); });
}

- (void)closePage {
    _service->ask([](Service& service, double) { service.close_page(); });
}

- (void)beginPairing {
    _service->ask([](Service& service, double now) { service.begin(now); });
}

- (void)typeNumber:(NSInteger)number {
    _service->ask([number](Service& service, double now) {
        service.type(static_cast<std::uint32_t>(number), now);
    });
}

- (void)remove:(VWPairedDevice*)glasses {
    const auto name = vw::pairing::name_of(glasses);
    _service->ask([name](Service& service, double) { service.remove(name); });
}

@end
