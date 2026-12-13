#include <VWClient/Voice/SoundNotices.hpp>

#import <TargetConditionals.h>

#include <VWClient/App/LaunchSetting.hpp>

#include <cstdlib>
#include <format>
#include <utility>

namespace vw::client {
namespace {

using Kind = voice::SoundNews::Kind;

/// Nobody reads while the sound is off.
constexpr std::size_t kMostWaiting = 32;

#if !TARGET_OS_OSX

voice::SoundNews news_of_interruption(NSDictionary* details) {
    const auto type = [details[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue];
    if (type == AVAudioSessionInterruptionTypeEnded) {
        return {Kind::InterruptionOver, "The system says: the interruption is over"};
    }
    const auto reason = [details[AVAudioSessionInterruptionReasonKey] unsignedIntegerValue];
    auto is_gone = false;
#if TARGET_OS_VISION
    // 5 is AVAudioSessionInterruptionReasonDeviceUnauthenticated, which has no name here.
    is_gone = reason == AVAudioSessionInterruptionReasonSceneWasBackgrounded || reason == 5;
#endif
    return {is_gone ? Kind::PlayerGone : Kind::Interrupted,
            std::format("The system says: interrupted, reason {}{}", reason,
                        is_gone ? ", so the player is gone" : "")};
}

NSString* words_of(AVAudioSessionRouteDescription* route) {
    NSString* in = [[route.inputs valueForKey:@"portType"] componentsJoinedByString:@"+"];
    NSString* out = [[route.outputs valueForKey:@"portType"] componentsJoinedByString:@"+"];
    return [NSString stringWithFormat:@"%@ and %@", in.length > 0 ? in : @"no microphone",
                                      out.length > 0 ? out : @"no loudspeaker"];
}

voice::SoundNews news_of_route(NSDictionary* details) {
    const auto reason = [details[AVAudioSessionRouteChangeReasonKey] unsignedIntegerValue];
    AVAudioSessionRouteDescription* before = details[AVAudioSessionRouteChangePreviousRouteKey];
    return {Kind::Remark,
            std::format("The system says: another way for the sound, reason {}, from {} to {}",
                        reason, words_of(before).UTF8String,
                        words_of(AVAudioSession.sharedInstance.currentRoute).UTF8String)};
}

#endif

}  // namespace

void SoundNotices::Inbox::post(voice::SoundNews one) {
    const std::scoped_lock lock{mutex};
    if (news.size() == kMostWaiting) {
        news.pop_front();
    }
    news.push_back(std::move(one));
}

template <typename Read>
id SoundNotices::observe(NSNotificationName name, id object, Read read) const {
    const auto inbox = inbox_;
    return [NSNotificationCenter.defaultCenter addObserverForName:name
                                                           object:object
                                                            queue:nil
                                                       usingBlock:^(NSNotification* notice) {
                                                         inbox->post(read(notice.userInfo));
                                                       }];
}

SoundNotices::SoundNotices()
    : breaks_left_(std::atoi(LaunchSetting::text("SoundBreaks", "0").c_str())) {
#if !TARGET_OS_OSX
    AVAudioSession* session = AVAudioSession.sharedInstance;
    session_observers_ = @[
        observe(AVAudioSessionInterruptionNotification, session, news_of_interruption),
        observe(AVAudioSessionRouteChangeNotification, session, news_of_route),
        observe(AVAudioSessionMediaServicesWereLostNotification, session,
                [](NSDictionary*) {
                    return voice::SoundNews{Kind::Remark,
                                            "The system says: its sound services broke down"};
                }),
        observe(AVAudioSessionMediaServicesWereResetNotification, session,
                [](NSDictionary*) {
                    return voice::SoundNews{Kind::Reset,
                                            "The system says: its sound services began anew"};
                })
    ];
#endif
}

SoundNotices::~SoundNotices() {
    for (id observer in session_observers_) {
        [NSNotificationCenter.defaultCenter removeObserver:observer];
    }
    if (engine_observer_ != nil) {
        [NSNotificationCenter.defaultCenter removeObserver:engine_observer_];
    }
}

void SoundNotices::watch(AVAudioEngine* engine) {
    if (engine_observer_ != nil) {
        [NSNotificationCenter.defaultCenter removeObserver:engine_observer_];
    }
    engine_observer_ =
        observe(AVAudioEngineConfigurationChangeNotification, engine, [](NSDictionary*) {
            return voice::SoundNews{Kind::Changed, "The system says: another format of the sound"};
        });
}

void SoundNotices::started(AVAudioEngine* engine) {
    if (breaks_left_ == 0) {
        return;
    }
    --breaks_left_;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_MSEC),
                   dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
                     [engine stop];
                     [NSNotificationCenter.defaultCenter
                         postNotificationName:AVAudioEngineConfigurationChangeNotification
                                       object:engine];
                   });
}

std::optional<voice::SoundNews> SoundNotices::take() {
    const std::scoped_lock lock{inbox_->mutex};
    if (inbox_->news.empty()) {
        return std::nullopt;
    }
    auto first = std::move(inbox_->news.front());
    inbox_->news.pop_front();
    return first;
}

}  // namespace vw::client
