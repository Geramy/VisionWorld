#include <VWClient/Voice/SoundSession.hpp>

#import <AVFAudio/AVFAudio.h>
#import <TargetConditionals.h>

#include <VWVoice/Codec/Sound.hpp>

#include <stdexcept>

namespace vw::client {

void SoundSession::check(BOOL was_done, NSError* error, const char* what) {
    if (!was_done) {
        const char* why = error == nil ? "unknown reason" : error.localizedDescription.UTF8String;
        throw std::runtime_error{std::string{what} + ": " + why};
    }
}

#if TARGET_OS_OSX

void SoundSession::open(bool) {}

void SoundSession::open_again() {}

void SoundSession::close() {}

std::string SoundSession::in_words() {
    return "the Mac's own devices";
}

#else

namespace {

AVAudioSessionCategoryOptions options_for([[maybe_unused]] bool with_microphone) {
    AVAudioSessionCategoryOptions options = AVAudioSessionCategoryOptionMixWithOthers;
#if TARGET_OS_IOS && !TARGET_OS_VISION
    if (with_microphone) {
        // Else a phone plays into the ear, as in a call.
        options |= AVAudioSessionCategoryOptionDefaultToSpeaker |
                   AVAudioSessionCategoryOptionAllowBluetoothA2DP;
    }
#endif
    return options;
}

}  // namespace

void SoundSession::open(bool with_microphone) {
    AVAudioSession* session = AVAudioSession.sharedInstance;
    NSError* error = nil;
    check([session setCategory:with_microphone ? AVAudioSessionCategoryPlayAndRecord
                                               : AVAudioSessionCategoryPlayback
                          mode:with_microphone ? AVAudioSessionModeVoiceChat
                                               : AVAudioSessionModeDefault
                       options:options_for(with_microphone)
                         error:&error],
          error, "the kind of sound");
    // Wishes only. in_words() tells what came of them.
    [session setPreferredSampleRate:voice::kSampleRate error:nil];
    [session setPreferredIOBufferDuration:0.01 error:nil];
#if TARGET_OS_VISION
    // We place the voices ourselves, so the system must not turn the result once more.
    check([session setIntendedSpatialExperience:AVAudioSessionSpatialExperienceBypassed
                                        options:nil
                                          error:&error],
          error, "spatial sound");
#endif
    check([session setActive:YES error:&error], error, "switching sound on");
}

void SoundSession::open_again() {
    NSError* error = nil;
    check([AVAudioSession.sharedInstance setActive:YES error:&error], error,
          "switching sound on again");
}

void SoundSession::close() {
    [AVAudioSession.sharedInstance
          setActive:NO
        withOptions:AVAudioSessionSetActiveOptionNotifyOthersOnDeactivation
              error:nil];
}

std::string SoundSession::in_words() {
    AVAudioSession* session = AVAudioSession.sharedInstance;
    NSString* route = [[session.currentRoute.outputs valueForKey:@"portType"]
        componentsJoinedByString:@"+"];
    auto* words = [NSMutableString
        stringWithFormat:@"%@, buffer %.1f ms, delay in %.1f ms, out %.1f ms", route,
                         session.IOBufferDuration * 1000, session.inputLatency * 1000,
                         session.outputLatency * 1000];
#if TARGET_OS_VISION
    [words appendFormat:@", spatial experience %ld",
                        static_cast<long>(session.intendedSpatialExperience)];
#endif
    return words.UTF8String;
}

#endif

}  // namespace vw::client
