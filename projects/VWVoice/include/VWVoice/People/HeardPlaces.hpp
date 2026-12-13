#pragma once

#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWVoice/People/Conversation.hpp>

#include <array>
#include <span>

namespace vw::voice {

/// Where the player's head is and where each voice comes from, in metres in the player's
/// room.
struct HeardPlaces {
    struct Voice {
        wire::Vec3 mouth{};
        /// What to multiply the voice with; see Earshot. 0 for an empty seat.
        float gain = 0.0F;
    };

    wire::Vec3 ears{};
    /// Both of length 1.
    wire::Vec3 ahead{0, 0, -1};
    wire::Vec3 up{0, 1, 0};
    std::array<Voice, Conversation::kSeats> voices{};

    /// Voices come from the mouths of `people` as they are drawn. Whoever is not among them
    /// is not heard.
    [[nodiscard]] static HeardPlaces of(const Conversation& conversation,
                                        std::span<const client::AvatarPose> people,
                                        const client::HeadPose& head,
                                        const client::RoomPlacement& room);
};

}  // namespace vw::voice
