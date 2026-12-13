#include <VWClient/Voice/TrialSpeech.hpp>

#include <VWVoice/Codec/Sound.hpp>
#include <VWVoice/Exchange/RateChanger.hpp>
#include <VWVoice/Microphone/Chime.hpp>

#import <AVFAudio/AVFAudio.h>

#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

/// One sentence after the other, as the system loses some when it gets several at once.
/// Only `queue` touches it, never the main thread: where there is no voice, the system may
/// keep whoever asks for one waiting for minutes.
struct Reading {
    dispatch_queue_t queue = dispatch_queue_create("trial speech", DISPATCH_QUEUE_SERIAL);
    AVSpeechSynthesizer* reader = [[AVSpeechSynthesizer alloc] init];
    TrialSpeech::Sentences sentences;
    std::function<void(TrialSpeech::Sentences)> done;
    /// The one being read.
    std::size_t part = 0;
};

void add(AVAudioPCMBuffer* buffer, std::vector<float>& sentence) {
    AVAudioFormat* plain = [[AVAudioFormat alloc] initWithCommonFormat:AVAudioPCMFormatFloat32
                                                            sampleRate:buffer.format.sampleRate
                                                              channels:1
                                                           interleaved:NO];
    AVAudioConverter* converter = [[AVAudioConverter alloc] initFromFormat:buffer.format
                                                                  toFormat:plain];
    AVAudioPCMBuffer* sound = [[AVAudioPCMBuffer alloc] initWithPCMFormat:plain
                                                            frameCapacity:buffer.frameLength];
    if (![converter convertToBuffer:sound fromBuffer:buffer error:nil]) {
        return;
    }
    voice::RateChanger changer{plain.sampleRate, double{voice::kSampleRate}};
    changer.change(std::span<const float>{sound.floatChannelData[0], sound.frameLength},
                   [&](std::span<const float> piece) {
                       sentence.insert(sentence.end(), piece.begin(), piece.end());
                   });
}

void read_next(const std::shared_ptr<Reading>& reading) {
    while (reading->part < voice::kTrialParts.size() &&
           voice::kTrialParts[reading->part].words.empty()) {
        ++reading->part;
    }
    const auto part = reading->part;
    if (part == voice::kTrialParts.size()) {
        reading->done(std::move(reading->sentences));
        return;
    }
    AVSpeechUtterance* utterance = [AVSpeechUtterance
        speechUtteranceWithString:@(std::string{voice::kTrialParts[part].words}.c_str())];
    utterance.voice = [AVSpeechSynthesisVoice voiceWithLanguage:@"en-US"];
    [reading->reader writeUtterance:utterance
                   toBufferCallback:^(AVAudioBuffer* buffer) {
                     std::vector<float> sound;
                     auto* pcm = static_cast<AVAudioPCMBuffer*>(buffer);
                     if (pcm.frameLength > 0) {
                         add(pcm, sound);
                     }
                     const bool is_end = pcm.frameLength == 0;
                     dispatch_async(reading->queue, [reading, part, is_end, sound] {
                         if (reading->part != part) {
                             return;
                         }
                         auto& sentence = reading->sentences[part];
                         sentence.insert(sentence.end(), sound.begin(), sound.end());
                         if (is_end) {
                             ++reading->part;
                             read_next(reading);
                         }
                     });
                   }];
}

}  // namespace

void TrialSpeech::make(std::function<void(Sentences)> done) {
    const auto queue = dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0);
    dispatch_async(queue, ^{
      const auto reading = std::make_shared<Reading>();
      reading->done = done;
      dispatch_async(reading->queue, ^{
        read_next(reading);
      });
    });
}

TrialSpeech::Sentences TrialSpeech::tones() {
    constexpr int kTimes = 6;
    constexpr auto kPause = std::size_t{voice::kSampleRate} / 4;
    std::vector<float> all;
    for (int i = 0; i < kTimes; ++i) {
        for (const auto sample : voice::Chime::make(i % 2 == 0)) {
            all.push_back(4.0F * sample);
        }
        all.resize(all.size() + kPause);
    }
    Sentences sentences;
    for (std::size_t part = 0; part < sentences.size(); ++part) {
        if (!voice::kTrialParts[part].words.empty()) {
            sentences[part] = all;
        }
    }
    return sentences;
}

}  // namespace vw::client
