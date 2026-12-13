#include <VWClient/Look/SavedLook.hpp>

#include <VWShared/Avatar/LookWire.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

NSString* const kKey = @"Look";

}  // namespace

std::shared_ptr<const avatar::AvatarLook> SavedLook::read() {
    NSData* data = [NSUserDefaults.standardUserDefaults dataForKey:kKey];
    const auto look = avatar::LookWire::from_bytes({static_cast<const std::byte*>(data.bytes), data.length});
    return look ? std::make_shared<const avatar::AvatarLook>(*look) : nullptr;
}

void SavedLook::write(const avatar::AvatarLook& look) {
    const auto bytes = avatar::LookWire::to_bytes(look);
    [NSUserDefaults.standardUserDefaults setObject:[NSData dataWithBytes:bytes.data() length:bytes.size()]
                                            forKey:kKey];
}

}  // namespace vw::client
