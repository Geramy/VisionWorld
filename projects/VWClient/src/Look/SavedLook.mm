#include <VWClient/Look/SavedLook.hpp>

#include <VWShared/Avatar/LookWire.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

NSString* const kLook = @"Look";
NSString* const kWaits = @"LookWaits";

}  // namespace

KeptLook SavedLook::read() {
    NSUserDefaults* saved = NSUserDefaults.standardUserDefaults;
    NSData* data = [saved dataForKey:kLook];
    const auto look = avatar::LookWire::from_bytes({static_cast<const std::byte*>(data.bytes), data.length});
    if (!look) {
        return {};
    }
    return {std::make_shared<const avatar::AvatarLook>(*look), [saved boolForKey:kWaits] == YES};
}

void SavedLook::write(const KeptLook& kept) {
    NSUserDefaults* saved = NSUserDefaults.standardUserDefaults;
    const auto bytes = avatar::LookWire::to_bytes(*kept.look);
    [saved setObject:[NSData dataWithBytes:bytes.data() length:bytes.size()] forKey:kLook];
    [saved setBool:kept.waits forKey:kWaits];
}

}  // namespace vw::client
