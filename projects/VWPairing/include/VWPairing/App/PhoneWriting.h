#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// See vw::pairing::FieldButton.
typedef NS_ENUM(NSInteger, VWFieldButton) { VWFieldButtonNone, VWFieldButtonDone, VWFieldButtonSend };

/// What the person's phones may write on the glasses; see vw::pairing::FieldDesk. Main thread
/// only.
NS_SWIFT_UI_ACTOR
@interface VWPhoneWriting : NSObject

/// Offers a field in place of the last one. `textNow` is asked for what is in it before a
/// phone does anything.
- (void)openField:(NSString*)label
           button:(VWFieldButton)button
     hasManyLines:(BOOL)hasManyLines
          textNow:(NSString* (^)(void))textNow;
- (void)closeField;
/// The text has changed, whoever did it.
- (void)look;

/// Whether the app is in front of somebody who is in the world. Phones do nothing otherwise.
@property(nonatomic) BOOL isAwake;
/// Whether the person lets their phones speak for them.
@property(nonatomic) BOOL maySpeak;

/// Puts the text into the field instead of what is there.
@property(nonatomic, copy, nullable) void (^onWrite)(NSString* text);
/// Presses the button beside it.
@property(nonatomic, copy, nullable) void (^onPress)(void);
/// Says it to people nearby. NO when that cannot be now.
@property(nonatomic, copy, nullable) BOOL (^onSay)(NSString* text);

@end

NS_ASSUME_NONNULL_END
