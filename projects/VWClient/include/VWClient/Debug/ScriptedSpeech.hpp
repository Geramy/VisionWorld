#pragma once

#include <VWClientCore/Speech/Remark.hpp>
#include <VWClientCore/World/AvatarPose.hpp>

#include <cstddef>
#include <span>
#include <vector>

namespace vw::client {

/// Lets the people nearby say something in turn, to see it without anybody to talk to.
/// Launch argument: -ScriptedSpeech and the seconds from one remark to the next.
class ScriptedSpeech {
public:
    ScriptedSpeech();

    void add_to(std::vector<Remark>& remarks, std::span<const AvatarPose> people, float seconds);

private:
    float every_seconds_;
    float now_ = 0.0F;
    std::size_t count_ = 0;
};

}  // namespace vw::client
