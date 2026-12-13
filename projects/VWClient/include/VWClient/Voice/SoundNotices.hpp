#pragma once

#import <AVFAudio/AVFAudio.h>

#include <VWVoice/Microphone/SoundNews.hpp>

#include <deque>
#include <memory>
#include <mutex>
#include <optional>

namespace vw::client {

/// Collects what the system says about sound, on whatever thread it does, for one thread to
/// take. Launch argument of development builds: -SoundBreaks and a number. So many engines
/// then stop 10 ms after their start, as they do when the system changes their format.
class SoundNotices {
public:
    SoundNotices();
    ~SoundNotices();
    SoundNotices(const SoundNotices&) = delete;
    SoundNotices& operator=(const SoundNotices&) = delete;

    /// In place of an earlier one. Call it before its first start.
    void watch(AVAudioEngine* engine);
    /// Call it after every start.
    void started(AVAudioEngine* engine);

    [[nodiscard]] std::optional<voice::SoundNews> take();

private:
    struct Inbox {
        void post(voice::SoundNews news);

        std::mutex mutex;
        std::deque<voice::SoundNews> news;
    };

    /// `read` makes news of a notice.
    template <typename Read>
    [[nodiscard]] id observe(NSNotificationName name, id object, Read read) const;

    std::shared_ptr<Inbox> inbox_ = std::make_shared<Inbox>();
    NSArray* session_observers_ = @[];
    id engine_observer_ = nil;
    int breaks_left_ = 0;
};

}  // namespace vw::client
