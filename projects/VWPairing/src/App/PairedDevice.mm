#import "MakePairedDevice.h"

#include <algorithm>

@implementation VWPairedDevice

- (instancetype)initWithPair:(const vw::pairing::Pair&)pair isConnected:(BOOL)isConnected {
    if (self = [super init]) {
        _name = [NSData dataWithBytes:pair.keys.name.data() length:pair.keys.name.size()];
        _pairedAt = [NSDate dateWithTimeIntervalSince1970:static_cast<double>(pair.paired_at)];
        _isConnected = isConnected;
        switch (pair.other) {
            case vw::pairing::DeviceKind::Phone:
                _kind = @"iPhone";
                break;
            case vw::pairing::DeviceKind::Tablet:
                _kind = @"iPad";
                break;
            case vw::pairing::DeviceKind::Computer:
                _kind = @"Mac";
                break;
            case vw::pairing::DeviceKind::Glasses:
                _kind = @"Apple Vision Pro";
                break;
        }
        if (_kind == nil) {
            _kind = @"Device";
        }
    }
    return self;
}

@end

namespace vw::pairing {

VWPairedDevice* make_paired_device(const Pair& pair, bool is_connected) {
    return [[VWPairedDevice alloc] initWithPair:pair isConnected:is_connected];
}

Bytes32 name_of(VWPairedDevice* device) {
    Bytes32 name{};
    [device.name getBytes:name.data() length:name.size()];
    return name;
}

VWPairingEnd end_for_app(ExchangeEnd end) {
    static_assert(static_cast<int>(ExchangeEnd::None) == VWPairingEndNone &&
                  static_cast<int>(ExchangeEnd::Paired) == VWPairingEndPaired &&
                  static_cast<int>(ExchangeEnd::Declined) == VWPairingEndDeclined &&
                  static_cast<int>(ExchangeEnd::TooLate) == VWPairingEndTooLate &&
                  static_cast<int>(ExchangeEnd::Lost) == VWPairingEndLost &&
                  static_cast<int>(ExchangeEnd::Meddled) == VWPairingEndMeddled &&
                  static_cast<int>(ExchangeEnd::NotKept) == VWPairingEndNotKept);
    return static_cast<VWPairingEnd>(end);
}

}  // namespace vw::pairing
