#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// See vw::pairing::ExchangeEnd.
typedef NS_ENUM(NSInteger, VWPairingEnd) {
    VWPairingEndNone,
    VWPairingEndPaired,
    VWPairingEndDeclined,
    VWPairingEndTooLate,
    VWPairingEndLost,
    VWPairingEndMeddled,
    VWPairingEndNotKept
};

/// Another device that this one is paired with. It never says whose it is.
NS_SWIFT_SENDABLE
@interface VWPairedDevice : NSObject

/// Tells it from the others.
@property(readonly) NSData* name;
/// Such as "iPhone", never a name that the device gave itself.
@property(readonly) NSString* kind;
@property(readonly) NSDate* pairedAt;
@property(readonly) BOOL isConnected;

@end

NS_ASSUME_NONNULL_END
