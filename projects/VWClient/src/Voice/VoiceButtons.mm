#include <VWClient/Voice/VoiceButtonsBridge.hpp>

#include <VWVoice/Trial/SpokenSentence.hpp>
#include <VWVoice/Codec/Loudness.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <optional>
#include <utility>

@implementation VWVoiceButtons {
    std::shared_ptr<vw::client::VoiceLink> _link;
    std::optional<vw::voice::SpokenSentence> _sentence;
    vw::client::VoiceLink::LemonFace _face;

}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::VoiceLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
        _link->wants_trial = VWVoiceButtons.offersTrial &&
                             [NSUserDefaults.standardUserDefaults boolForKey:@"VoiceTrial"];
    }
    return self;
}

+ (BOOL)offersTrial {
#ifdef VW_DEVELOPMENT
    return YES;
#else
    return NO;
#endif
}

- (void)pressMicrophone {
    _link->was_pressed = true;
}

- (uint64_t)ownBot {
    return static_cast<uint64_t>(_link->own_bot.load());
}

- (uint64_t)takeRequestedBot {
    return static_cast<uint64_t>(_link->requested_bot.exchange(vw::PlayerId{}));
}

- (uint64_t)takeFreshBot {
    return static_cast<uint64_t>(_link->fresh_bot.exchange(vw::PlayerId{}));
}

- (BOOL)takeDevelopmentMessageDismissal {
#ifdef VW_DEVELOPMENT
    return _link->lemon_message_dismiss.exchange(false);
#else
    return NO;
#endif
}

- (void)setDevelopmentMessageShown:(BOOL)shown {
#ifdef VW_DEVELOPMENT
    _link->lemon_message_shown = shown;
#else
    (void)shown;
#endif
}

- (BOOL)beginPrivateTurn:(uint64_t)bot {
    if (bot == 0 || self.ownBot != bot || _link->is_trying) {
        return NO;
    }
    [self pausePrivateTurn];
    vw::voice::StepSound stale;
    while (_link->private_mic.samples.read(stale) > 0) {}
    _sentence.emplace(vw::voice::SpokenSentence::End::PauseAfterSpeech);
    _link->private_mic_failed = false;
    _link->private_mic.route = vw::voice::PrivateMicrophone::Route::Listen;
    return YES;
}

- (BOOL)privateMicReady { return _link->private_mic_ready; }
- (BOOL)privateMicFailed { return _link->private_mic_failed; }

- (void)pausePrivateTurn {
    _link->private_mic.route = vw::voice::PrivateMicrophone::Route::Quiet;
}

- (void)showLemonExpression:(VWLemonExpression)expression bot:(uint64_t)bot {
    if (bot == self.ownBot || expression == VWLemonExpressionIdle) {
        _face = {static_cast<vw::PlayerId>(bot), expression};
        _link->lemon_face.publish(_face);
        _link->lemon_active = expression != VWLemonExpressionIdle;
    }
}

- (void)endPrivateConversation {
    if (_link->private_mic.route == vw::voice::PrivateMicrophone::Route::World) { return; }
    [self pausePrivateTurn];
    vw::voice::StepSound stale;
    while (_link->private_mic.samples.read(stale) > 0) {}
    _sentence.reset();
    _link->private_mic.route = vw::voice::PrivateMicrophone::Route::ResumeWorld;
}

- (nullable NSData*)takeUtterance {
    if (!_sentence || _link->private_mic.route != vw::voice::PrivateMicrophone::Route::Listen) {
        return nil;
    }
    vw::voice::StepSound frame;
    while (const auto count = _link->private_mic.samples.read(frame)) {
        const auto captured = std::span{frame}.first(count);
        if (_face.expression == VWLemonExpressionListening) {
            _face.level = vw::voice::shown_level(vw::voice::loudness_of(captured));
            _link->lemon_face.publish(_face);
        }
        _sentence->add(captured);
        if (!_sentence->has_ended()) {
            continue;
        }
        const auto samples = _sentence->take_as_heard();
        if (samples.empty()) {
            continue;
        }
        [self pausePrivateTurn];
        // RIFF PCM, mono, signed 16-bit little endian. Apple devices are little endian.
        if (samples.size() > (std::numeric_limits<uint32_t>::max() - 36) / sizeof(int16_t)) {
            _link->private_mic_failed = true;
            return nil;
        }
        const uint32_t bytes = static_cast<uint32_t>(samples.size() * sizeof(int16_t));
        const uint32_t header[] = {0x46464952, bytes + 36, 0x45564157, 0x20746d66, 16,
                                   0x00010001, vw::voice::kSampleRate, vw::voice::kSampleRate * 2,
                                   0x00100002, 0x61746164, bytes};
        NSMutableData* wav = [NSMutableData dataWithLength:sizeof(header) + bytes];
        std::memcpy(wav.mutableBytes, header, sizeof(header));
        auto* pcm = reinterpret_cast<int16_t*>(static_cast<std::byte*>(wav.mutableBytes) + sizeof(header));
        std::ranges::transform(samples, pcm, [](float sample) {
            return static_cast<int16_t>(std::lround(std::clamp(sample, -1.0F, 1.0F) * 32767.0F));
        });
        return wav;
    }
    return nil;
}

- (nullable NSString*)takeNotice {
    const auto words = _link->notices.take();
    return words ? @(words->c_str()) : nil;
}

- (void)pressTrial {
    _link->wants_trial = true;
}

@end
