#pragma once

#import <VWPairing/App/GlassesField.h>
#import <VWPairing/App/PhoneWriting.h>

#include <VWPairing/Typing/FieldDesk.hpp>

#include <functional>

@interface VWPhoneWriting ()
/// `tell` may be called on the main thread and must not wait.
- (instancetype)initWithTell:(std::function<void(vw::pairing::FieldDesk::News)>)tell;
- (void)phone:(const vw::pairing::Bytes32&)phone does:(const std::optional<vw::pairing::PhoneWord>&)word;
@end

@interface VWGlassesField ()
- (instancetype)initWithTell:(std::function<void(vw::pairing::PhoneWord)>)tell;
- (void)hear:(const std::optional<vw::pairing::GlassesWord>&)word;
@end
