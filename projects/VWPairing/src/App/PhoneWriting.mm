#import "MakeWriting.h"

namespace {

using vw::pairing::FieldButton;
using vw::pairing::FieldDesk;

static_assert(static_cast<int>(FieldButton::None) == VWFieldButtonNone &&
              static_cast<int>(FieldButton::Done) == VWFieldButtonDone &&
              static_cast<int>(FieldButton::Send) == VWFieldButtonSend);

}  // namespace

@implementation VWPhoneWriting {
    std::function<void(FieldDesk::News)> _tell;
    FieldDesk _desk;
    NSString* (^_textNow)(void);
}

- (instancetype)initWithTell:(std::function<void(FieldDesk::News)>)tell {
    if (self = [super init]) {
        _tell = std::move(tell);
    }
    return self;
}

- (void)openField:(NSString*)label
           button:(VWFieldButton)button
     hasManyLines:(BOOL)hasManyLines
          textNow:(NSString* (^)(void))textNow {
    _textNow = [textNow copy];
    _desk.open({.label = label.UTF8String,
                .button = static_cast<FieldButton>(button),
                .has_many_lines = static_cast<bool>(hasManyLines)},
               _textNow().UTF8String);
    [self tellNews];
}

- (void)closeField {
    _textNow = nil;
    _desk.close();
    [self tellNews];
}

- (void)look {
    if (_textNow != nil) {
        _desk.holds(_textNow().UTF8String);
        [self tellNews];
    }
}

- (void)setIsAwake:(BOOL)isAwake {
    _isAwake = isAwake;
    _desk.set_awake(isAwake);
    [self tellNews];
}

- (void)setMaySpeak:(BOOL)maySpeak {
    _maySpeak = maySpeak;
    _desk.set_may_speak(maySpeak);
    [self tellNews];
}

- (void)phone:(const vw::pairing::Bytes32&)phone does:(const std::optional<vw::pairing::PhoneWord>&)word {
    if (!word) {
        _desk.arrive(phone);
        [self tellNews];
        return;
    }
    [self look];
    if (const auto order = _desk.hear(phone, *word)) {
        [self carryOut:*order];
    }
    [self look];
    [self tellNews];
}

- (void)carryOut:(const FieldDesk::Order&)order {
    using Kind = FieldDesk::Order::Kind;
    switch (order.kind) {
        case Kind::Write:
            if (_onWrite != nil) {
                _onWrite(@(order.text.c_str()));
            }
            break;
        case Kind::Press:
            if (_onPress != nil) {
                _onPress();
            }
            break;
        case Kind::Say: {
            const bool is_said = _onSay != nil && _onSay(@(order.text.c_str()));
            using vw::pairing::SayAnswer;
            _tell({{order.phone, vw::pairing::SaidWord{order.number, is_said ? SayAnswer::Said : SayAnswer::NotNow}}});
            break;
        }
    }
}

- (void)tellNews {
    auto news = _desk.take_news();
    if (!news.empty()) {
        _tell(std::move(news));
    }
}

@end
