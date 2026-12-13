#pragma once

#import <VWPairing/App/GlassesField.h>
#import <VWPairing/App/PairedDevice.h>

NS_ASSUME_NONNULL_BEGIN

/// See vw::pairing::Glasses.
typedef NS_ENUM(NSInteger, VWGlassesSeen) { VWGlassesSeenNone, VWGlassesSeenUnpaired, VWGlassesSeenOwn };

/// Why the person cannot pair now; see vw::pairing::PhoneRefusal.
typedef NS_ENUM(NSInteger, VWPairingRefusal) {
    VWPairingRefusalNone,
    VWPairingRefusalNoGlasses,
    VWPairingRefusalSeveralGlasses,
    VWPairingRefusalNoAnswer,
    VWPairingRefusalTooManyTries
};

typedef NS_ENUM(NSInteger, VWPairingStep) {
    VWPairingStepNone,
    VWPairingStepWaiting,
    VWPairingStepAsksForNumber,
    /// The number was right, and the person has to say yes on the glasses.
    VWPairingStepWaitsForYes
};

/// How things stand between the phone and the person's glasses.
NS_SWIFT_SENDABLE
@interface VWMyGlassesNews : NSObject

/// NO when the person does not let the app look at their network.
@property(readonly) BOOL mayLook;
@property(readonly) VWGlassesSeen seen;
@property(readonly) VWPairingStep step;
@property(readonly) VWPairingRefusal refusal;
/// How the last try ended.
@property(readonly) VWPairingEnd end;
/// How often the person has typed a wrong number in this try.
@property(readonly) NSInteger wrongNumbers;
/// The glasses of the person are there, but do not let this phone in.
@property(readonly) BOOL isRefused;
@property(readonly) NSArray<VWPairedDevice*>* glasses;

@end

/// Looks for the person's glasses, pairs with them and stays connected. Main thread only.
NS_SWIFT_UI_ACTOR
@interface VWMyGlasses : NSObject

/// Ask a few times a second.
@property(readonly) VWMyGlassesNews* news;
@property(readonly) VWGlassesField* field;

- (void)openPage;
- (void)closePage;
/// Only when the person touches a button, never by itself.
- (void)beginPairing;
- (void)typeNumber:(NSInteger)number NS_SWIFT_NAME(type(_:));
- (void)remove:(VWPairedDevice*)glasses;

@end

NS_ASSUME_NONNULL_END
