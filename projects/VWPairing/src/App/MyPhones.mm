#import <VWPairing/App/MyPhones.h>

#import "MakePairedDevice.h"
#import "MakeWriting.h"
#include "OwnStore.hpp"

#include <VWPairing/Service/GlassesService.hpp>
#include <VWPairing/Service/ServiceThread.hpp>

namespace {

using Service = vw::pairing::GlassesService<vw::pairing::SystemCrypto, vw::pairing::PairKeychain>;

}  // namespace

@implementation VWMyPhonesNews

- (instancetype)initWithNews:(const Service::News&)news {
    if (self = [super init]) {
        _isPageOpen = news.is_page_open;
        _end = vw::pairing::end_for_app(news.end);
        if (news.number) {
            _number = [NSString stringWithFormat:@"%03u %03u", *news.number / 1000, *news.number % 1000];
        }
        NSMutableArray<VWPairedDevice*>* phones = [NSMutableArray array];
        for (const auto& phone : news.phones) {
            [phones addObject:vw::pairing::make_paired_device(phone.pair, phone.is_connected)];
        }
        _phones = phones;
    }
    return self;
}

@end

@implementation VWMyPhones {
    std::unique_ptr<vw::pairing::ServiceThread<Service>> _service;
}

- (instancetype)init {
    if (self = [super init]) {
        __weak VWMyPhones* weakSelf = self;
        _writing = [[VWPhoneWriting alloc] initWithTell:[weakSelf](vw::pairing::FieldDesk::News news) {
            [weakSelf tell:std::move(news)];
        }];
        __weak VWPhoneWriting* writing = _writing;
        _service = std::make_unique<vw::pairing::ServiceThread<Service>>([writing] {
            auto service = std::make_unique<Service>(vw::pairing::system_crypto(), vw::pairing::own_store());
            service->set_listener([writing](const auto& said) {
                // A block would keep only the reference.
                const auto news = said;
                dispatch_async(dispatch_get_main_queue(), ^{
                    [writing phone:news.phone does:news.word];
                });
            });
            return service;
        });
    }
    return self;
}

- (void)tell:(vw::pairing::FieldDesk::News)news {
    _service->ask([news = std::move(news)](Service& service, double) {
        for (const auto& [phone, word] : news) {
            service.tell(phone, word);
        }
    });
}

- (VWMyPhonesNews*)news {
    return [[VWMyPhonesNews alloc] initWithNews:_service->news()];
}

- (void)openPage {
    _service->ask([](Service& service, double now) { service.open_page(now); });
}

- (void)closePage {
    _service->ask([](Service& service, double now) { service.close_page(now); });
}

- (void)answer:(BOOL)isRight {
    _service->ask([isRight](Service& service, double now) { service.answer(isRight, now); });
}

- (void)remove:(VWPairedDevice*)phone {
    const auto name = vw::pairing::name_of(phone);
    _service->ask([name](Service& service, double now) { service.remove(name, now); });
}

@end
