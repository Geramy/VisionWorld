#pragma once

#import <VWPairing/App/PhoneWriting.h>

NS_ASSUME_NONNULL_BEGIN

/// See vw::pairing::SayAnswer.
typedef NS_ENUM(NSInteger, VWSayAnswer) {
    VWSayAnswerNone,
    VWSayAnswerSaid,
    VWSayAnswerNotNow,
    VWSayAnswerNotAllowed
};

/// The text field that is open on the glasses, for the phone to write in; see
/// vw::pairing::FieldMirror. Main thread only.
NS_SWIFT_UI_ACTOR
@interface VWGlassesField : NSObject

/// Nil while no field is open.
@property(readonly, nullable) NSString* label;
@property(readonly) VWFieldButton button;
@property(readonly) BOOL hasManyLines;
/// There is text in it that the glasses keep until somebody asks for it here.
@property(readonly) BOOL hidesText;
@property(readonly) NSString* text;
/// Grows whenever `text` has become another one that was not written here.
@property(readonly) NSInteger turns;

/// Somebody is in the world with the glasses.
@property(readonly) BOOL isInWorld;
/// Whether the phone may say something to people nearby now.
@property(readonly) BOOL maySpeak;
@property(readonly) VWSayAnswer answer;

/// Called after the glasses have said something.
@property(nonatomic, copy, nullable) void (^onNews)(void);

- (void)open;
/// The whole text. `turns` is what it was when the person wrote this. NO when the glasses
/// cannot take it.
- (BOOL)type:(NSString*)text at:(NSInteger)turns NS_SWIFT_NAME(type(_:at:));
- (void)submit:(NSString*)text at:(NSInteger)turns NS_SWIFT_NAME(submit(_:at:));
- (BOOL)say:(NSString*)text NS_SWIFT_NAME(say(_:));

@end

NS_ASSUME_NONNULL_END
