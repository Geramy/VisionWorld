#include <VWClient/Voice/VoiceDevice.hpp>

#import <TargetConditionals.h>

#include <VWClient/Voice/SoundSession.hpp>
#include <VWVoice/Codec/Sound.hpp>
#include <VWVoice/Exchange/RateChanger.hpp>
#include <VWVoice/Microphone/Chime.hpp>

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>

namespace vw::client {
namespace {

AVAudioFormat* voice_format() {
    return [[AVAudioFormat alloc] initStandardFormatWithSampleRate:voice::kSampleRate channels:1];
}

/// Through headphones and in a headset a voice is heard where it is. A loudspeaker that
/// plays for both ears at once would only colour it.
AVAudio3DMixingRenderingAlgorithm way_to_the_ears() {
#if TARGET_OS_VISION
    return AVAudio3DMixingRenderingAlgorithmHRTFHQ;
#else
    return AVAudio3DMixingRenderingAlgorithmAuto;
#endif
}

}  // namespace

VoiceDevice::VoiceDevice(Calls calls) : calls_(std::move(calls)) {}

VoiceDevice::~VoiceDevice() {
    stop();
}

template <typename Deed>
std::string VoiceDevice::attempt(Deed deed) {
    // AVAudioEngine throws exceptions of its own when a connection is not possible.
    @try {
        try {
            deed();
            return {};
        } catch (const std::runtime_error& error) {
            return error.what();
        }
    } @catch (NSException* exception) {
        return exception.reason == nil ? "exception" : exception.reason.UTF8String;
    }
}

std::string VoiceDevice::start(bool with_microphone) {
    if (session_has_microphone_ == true && !with_microphone) {
        // The system's sign for the microphone has to go.
        stop();
    } else {
        stop_engine();
    }
    auto trouble = attempt([&] {
        session_has_microphone_ = with_microphone;
        SoundSession::open(with_microphone);
        build(with_microphone);
        run_engine();
    });
    if (!trouble.empty()) {
        stop();
    }
    return trouble;
}

std::string VoiceDevice::resume() {
    return attempt([&] {
        SoundSession::open_again();
        if (!fits()) {
            stop_engine();
            build(session_has_microphone_ == true);
        }
        run_engine();
    });
}

void VoiceDevice::run_engine() {
    *samples_heard_ = 0;
    NSError* error = nil;
    SoundSession::check([engine_ startAndReturnError:&error], error, "starting");
    notices_.started(engine_);
}

bool VoiceDevice::fits() const {
    return engine_ != nil && [engine_.outputNode outputFormatForBus:0].sampleRate == rate_out_ &&
           (!has_microphone_ || [[engine_.inputNode outputFormatForBus:0] isEqual:format_in_]);
}

void VoiceDevice::stop_engine() {
    [engine_ stop];
    engine_ = nil;
    room_ = nil;
    voices_ = {};
    bell_ = nil;
    has_microphone_ = false;
}

void VoiceDevice::stop() {
    stop_engine();
    if (std::exchange(session_has_microphone_, std::nullopt)) {
        SoundSession::close();
    }
}

bool VoiceDevice::is_running() const {
    return engine_.isRunning;
}

void VoiceDevice::set_bare(bool is_bare) {
    is_bare_ = is_bare;
    if (has_microphone_) {
        engine_.inputNode.voiceProcessingBypassed = is_bare;
    }
}

void VoiceDevice::chime(bool rises) {
    if (!is_running()) {
        return;
    }
    const auto sound = voice::Chime::make(rises);
    AVAudioPCMBuffer* buffer =
        [[AVAudioPCMBuffer alloc] initWithPCMFormat:voice_format()
                                      frameCapacity:static_cast<AVAudioFrameCount>(sound.size())];
    buffer.frameLength = buffer.frameCapacity;
    std::ranges::copy(sound, buffer.floatChannelData[0]);
    [bell_ scheduleBuffer:buffer completionHandler:nil];
    [bell_ play];
}

void VoiceDevice::place(const voice::HeardPlaces& places) {
    heard_places_ = places;
    if (engine_ == nil) {
        return;
    }
    const auto& ears = places.ears;
    room_.listenerPosition = AVAudioMake3DPoint(ears.x(), ears.y(), ears.z());
    room_.listenerVectorOrientation = AVAudioMake3DVectorOrientation(
        AVAudioMake3DVector(places.ahead.x(), places.ahead.y(), places.ahead.z()),
        AVAudioMake3DVector(places.up.x(), places.up.y(), places.up.z()));
    for (std::size_t seat = 0; seat < kSeats; ++seat) {
        const auto& mouth = places.voices[seat].mouth;
        voices_[seat].position = AVAudioMake3DPoint(mouth.x(), mouth.y(), mouth.z());
        voices_[seat].volume = places.voices[seat].gain;
    }
}

void VoiceDevice::build(bool with_microphone) {
    engine_ = [[AVAudioEngine alloc] init];
    notices_.watch(engine_);
    if (with_microphone && !(TARGET_OS_OSX && private_turn_)) {
        NSError* error = nil;
        SoundSession::check([engine_.inputNode setVoiceProcessingEnabled:YES error:&error], error,
                            "echo cancellation");
    }
    if (with_microphone) {
        has_microphone_ = true;
        add_microphone();
    }
    add_voices();
    place(voice::HeardPlaces{heard_places_});
    bell_ = [[AVAudioPlayerNode alloc] init];
    [engine_ attachNode:bell_];
    [engine_ connect:bell_ to:engine_.mainMixerNode format:voice_format()];
    [engine_ prepare];
}

void VoiceDevice::add_microphone() {
    AVAudioInputNode* input = engine_.inputNode;
    if (input.isVoiceProcessingEnabled) {
        input.voiceProcessingOtherAudioDuckingConfiguration = {
            .enableAdvancedDucking = NO, .duckingLevel = AVAudioVoiceProcessingOtherAudioDuckingLevelMin};
        input.voiceProcessingBypassed = is_bare_;
    }

    AVAudioFormat* format = [input outputFormatForBus:0];
    format_in_ = format;
    const auto changer =
        std::make_shared<voice::RateChanger>(format.sampleRate, double{voice::kSampleRate});
    const auto hear = calls_.hear;
    const auto samples_heard = samples_heard_;
    AVAudioSinkNode* sink = [[AVAudioSinkNode alloc]
        initWithReceiverBlock:^OSStatus(const AudioTimeStamp*, AVAudioFrameCount count,
                                        const AudioBufferList* sound) {
          samples_heard->fetch_add(count, std::memory_order_relaxed);
          // The first channel is the voice when there are more.
          const auto* samples = static_cast<const float*>(sound->mBuffers[0].mData);
          if (samples != nullptr && sound->mBuffers[0].mNumberChannels == 1) {
              changer->change(std::span{samples, count}, hear);
          }
          return noErr;
        }];
    [engine_ attachNode:sink];
    [engine_ connect:input to:sink format:format];
}

void VoiceDevice::add_voices() {
    room_ = [[AVAudioEnvironmentNode alloc] init];
    [engine_ attachNode:room_];
    // Distance is our own matter; see voice::Earshot.
    room_.distanceAttenuationParameters.rolloffFactor = 0.0F;
    const auto rate = [engine_.outputNode outputFormatForBus:0].sampleRate;
    rate_out_ = rate;
    [engine_ connect:room_
                  to:engine_.mainMixerNode
              format:[[AVAudioFormat alloc]
                         initStandardFormatWithSampleRate:rate > 0 ? rate : voice::kSampleRate
                                                 channels:2]];
    for (std::size_t seat = 0; seat < kSeats; ++seat) {
        const auto play = calls_.play;
        AVAudioSourceNode* source = [[AVAudioSourceNode alloc]
            initWithFormat:voice_format()
               renderBlock:^OSStatus(BOOL*, const AudioTimeStamp*, AVAudioFrameCount count,
                                     AudioBufferList* out) {
                 play(seat, std::span{static_cast<float*>(out->mBuffers[0].mData), count});
                 return noErr;
               }];
        [engine_ attachNode:source];
        [engine_ connect:source to:room_ format:voice_format()];
        source.renderingAlgorithm = way_to_the_ears();
        source.sourceMode = AVAudio3DMixingSourceModePointSource;
        source.reverbBlend = 0.0F;
        source.volume = 0.0F;
        voices_[seat] = source;
    }
}

std::string VoiceDevice::in_words() const {
    if (engine_ == nil) {
        return "Voice device: off";
    }
    AVAudioFormat* out = [engine_.outputNode outputFormatForBus:0];
    AVAudioFormat* in = has_microphone_ ? [engine_.inputNode outputFormatForBus:0] : nil;
    const bool cancels_echo = has_microphone_ && engine_.inputNode.isVoiceProcessingEnabled;
    return [NSString stringWithFormat:@"Voice device: out %.0f Hz x %u, in %.0f Hz x %u, "
                                      @"echo cancellation %@, ",
                                      out.sampleRate, out.channelCount, in.sampleRate,
                                      in.channelCount, cancels_echo ? @"on" : @"off"]
               .UTF8String +
           SoundSession::in_words();
}

}  // namespace vw::client
