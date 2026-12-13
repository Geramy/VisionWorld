#import "MakeWriting.h"

#include <VWPairing/Typing/FieldMirror.hpp>

@implementation VWGlassesField {
    std::function<void(vw::pairing::PhoneWord)> _tell;
    vw::pairing::FieldMirror _mirror;
}

- (instancetype)initWithTell:(std::function<void(vw::pairing::PhoneWord)>)tell {
    if (self = [super init]) {
        _tell = std::move(tell);
    }
    return self;
}

- (void)hear:(const std::optional<vw::pairing::GlassesWord>&)word {
    _mirror.hear(word);
    if (_onNews != nil) {
        _onNews();
    }
}

- (NSString*)label {
    return _mirror.field() ? @(_mirror.field()->label.c_str()) : nil;
}

- (VWFieldButton)button {
    return _mirror.field() ? static_cast<VWFieldButton>(_mirror.field()->button) : VWFieldButtonNone;
}

- (BOOL)hasManyLines {
    return _mirror.field() && _mirror.field()->has_many_lines;
}

- (BOOL)hidesText {
    return _mirror.hides_text();
}

- (NSString*)text {
    NSString* text = @(_mirror.text().c_str());
    return text != nil ? text : @"";
}

- (NSInteger)turns {
    return _mirror.turns();
}

- (BOOL)isInWorld {
    return _mirror.is_in_world();
}

- (BOOL)maySpeak {
    return _mirror.may_speak();
}

- (VWSayAnswer)answer {
    using vw::pairing::SayAnswer;
    static_assert(static_cast<int>(SayAnswer::Said) + 1 == VWSayAnswerSaid &&
                  static_cast<int>(SayAnswer::NotNow) + 1 == VWSayAnswerNotNow &&
                  static_cast<int>(SayAnswer::NotAllowed) + 1 == VWSayAnswerNotAllowed);
    const auto answer = _mirror.answer();
    return answer ? static_cast<VWSayAnswer>(static_cast<int>(*answer) + 1) : VWSayAnswerNone;
}

- (BOOL)tell:(const std::optional<vw::pairing::PhoneWord>&)word {
    if (word) {
        _tell(*word);
    }
    return word.has_value();
}

- (void)open {
    [self tell:_mirror.open()];
}

- (BOOL)type:(NSString*)text at:(NSInteger)turns {
    return [self tell:_mirror.type(text.UTF8String, static_cast<std::uint32_t>(turns))];
}

- (void)submit:(NSString*)text at:(NSInteger)turns {
    for (auto& word : _mirror.submit(text.UTF8String, static_cast<std::uint32_t>(turns))) {
        _tell(std::move(word));
    }
}

- (BOOL)say:(NSString*)text {
    return [self tell:_mirror.say(text.UTF8String)];
}

@end
