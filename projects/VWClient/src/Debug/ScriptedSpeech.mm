#include <VWClient/Debug/ScriptedSpeech.hpp>

#import <Foundation/Foundation.h>

#include <array>

namespace vw::client {
namespace {

constexpr std::array kSentences{
    "Hi!",
    "Shall we walk down to the lake?",
    "I have been looking for you all morning. Where did you go after the storm?",
    "Über den Bergen schneit es schon.",
    "ここからの眺めは最高ですね。山まで歩いて行きませんか？",
    "Nobody can read all of this while walking past, so a long message has to end somewhere, "
    "and the chat page has the rest of it for those who want to know how it goes on.",
    "Yes 👍",
    "مرحبا، هل نذهب إلى البحيرة؟",
};

}  // namespace

ScriptedSpeech::ScriptedSpeech()
    : every_seconds_([NSUserDefaults.standardUserDefaults floatForKey:@"ScriptedSpeech"]) {}

void ScriptedSpeech::add_to(std::vector<Remark>& remarks, std::span<const AvatarPose> people,
                            float seconds) {
    if (every_seconds_ <= 0.0F || people.empty()) {
        return;
    }
    now_ += seconds;
    if (now_ < every_seconds_) {
        return;
    }
    now_ = 0.0F;
    remarks.push_back({.speaker = people[count_ % people.size()].player,
                       .text = kSentences[count_ % kSentences.size()],
                       .heard_at = std::chrono::steady_clock::now()});
    ++count_;
}

}  // namespace vw::client
