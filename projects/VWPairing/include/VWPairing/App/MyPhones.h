#pragma once

#import <VWPairing/App/PairedDevice.h>
#import <VWPairing/App/PhoneWriting.h>

NS_ASSUME_NONNULL_BEGIN

/// How things stand between the glasses and the person's phones.
NS_SWIFT_SENDABLE
@interface VWMyPhonesNews : NSObject

/// Whether a phone may pair now.
@property(readonly) BOOL isPageOpen;
/// To compare with the phone, in two groups of three digits. Nil while no phone asks.
@property(readonly, nullable) NSString* number;
/// How the last try ended.
@property(readonly) VWPairingEnd end;
@property(readonly) NSArray<VWPairedDevice*>* phones;

@end

/// Pairs the glasses with phones, and keeps them connected. Main thread only.
NS_SWIFT_UI_ACTOR
@interface VWMyPhones : NSObject

/// Ask a few times a second while somebody looks at it.
@property(readonly) VWMyPhonesNews* news;
@property(readonly) VWPhoneWriting* writing;

/// Only when the person has shown who they are. Closing is the same as a no.
- (void)openPage;
- (void)closePage;
/// Whether the person's own phone says that the number is right.
- (void)answer:(BOOL)isRight;
- (void)remove:(VWPairedDevice*)phone;

@end

NS_ASSUME_NONNULL_END
