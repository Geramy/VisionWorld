#pragma once

#import <VWPairing/App/MyGlasses.h>

NS_ASSUME_NONNULL_BEGIN

/// See vw::pairing::PhoneMode.
typedef NS_ENUM(NSInteger, VWPhoneMode) {
    VWPhoneModeLooking,
    VWPhoneModePlayer,
    VWPhoneModeCompanion
};

/// See vw::pairing::PhoneOffer.
typedef NS_ENUM(NSInteger, VWPhoneOffer) {
    VWPhoneOfferNone,
    VWPhoneOfferPairGlasses,
    VWPhoneOfferContinueOnGlasses,
    VWPhoneOfferContinueOnPhone
};

/// Gives Swift the rules of vw::pairing::ModeChooser. Main thread only.
NS_SWIFT_UI_ACTOR
@interface VWModeKeeper : NSObject

@property(readonly) VWPhoneMode mode;
@property(readonly) VWPhoneOffer offer;
@property(readonly) BOOL explainsPermission;

/// Call both a few times a second.
- (void)see:(VWMyGlassesNews*)news;
- (void)advance;

- (void)choose:(VWPhoneMode)mode;
- (void)accept;
- (void)decline;

@end

NS_ASSUME_NONNULL_END
