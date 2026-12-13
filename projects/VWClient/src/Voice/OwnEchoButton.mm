#include <VWClient/Voice/OwnEchoBridge.hpp>

#include <VWClient/Voice/OwnEcho.hpp>
#include <VWVoice/Codec/Loudness.hpp>

#include <thread>
#include <utility>

using vw::client::OwnEcho;

static_assert(static_cast<NSInteger>(OwnEcho::State::Listening) == VWEchoStateListening &&
              static_cast<NSInteger>(OwnEcho::State::Failed) == VWEchoStateFailed);

@implementation VWOwnEcho {
    std::shared_ptr<vw::client::VoiceLink> _link;
    /// Null until the player wants it.
    std::unique_ptr<OwnEcho> _echo;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::VoiceLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
    }
    return self;
}

- (VWEchoState)state {
    return _echo ? static_cast<VWEchoState>(_echo->state()) : VWEchoStateOff;
}

- (float)level {
    return _echo ? vw::voice::shown_level(_echo->loudness()) : 0.0F;
}

- (void)start {
    if (!_echo) {
        _echo = std::make_unique<OwnEcho>(_link);
    }
    _echo->start();
}

- (void)stop {
    if (_echo) {
        // It ends only when the system has started the microphone, and the page cannot wait for
        // that.
        std::thread{[echo = std::move(_echo)] {}}.detach();
    }
}

@end
