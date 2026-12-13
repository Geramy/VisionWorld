#include <VWVoice/People/HeardPlaces.hpp>

#include <VWVoice/People/Earshot.hpp>

#include <algorithm>
#include <cmath>

namespace vw::voice {
namespace {

/// Of a life-size figure, over the ground and before its middle.
constexpr float kMouthHeight = 1.58F;
constexpr float kMouthAhead = 0.1F;

wire::Vec3 mouth_of(const client::AvatarPose& person) {
    const auto ahead = kMouthAhead * person.scale;
    return {person.offset.x() - ahead * std::sin(person.yaw),
            person.offset.y() + kMouthHeight * person.scale,
            person.offset.z() - ahead * std::cos(person.yaw)};
}

}  // namespace

HeardPlaces HeardPlaces::of(const Conversation& conversation,
                            std::span<const client::AvatarPose> people,
                            const client::HeadPose& head, const client::RoomPlacement& room) {
    HeardPlaces places;
    places.ears = {head.x, head.y, head.z};
    const auto level = std::cos(head.pitch);
    const auto steep = std::sin(head.pitch);
    places.ahead = {-std::sin(head.yaw) * level, steep, -std::cos(head.yaw) * level};
    places.up = {std::sin(head.yaw) * steep, level, std::cos(head.yaw) * steep};
    for (std::size_t seat = 0; seat < places.voices.size(); ++seat) {
        const auto player = conversation.at(seat);
        const auto person = player ? std::ranges::find(people, *player, &client::AvatarPose::player)
                                   : people.end();
        if (person == people.end() || person->is_blocked) {
            continue;
        }
        auto& voice = places.voices[seat];
        voice.mouth = room.to_room(mouth_of(*person));
        voice.gain = Earshot::gain(std::hypot(voice.mouth.x() - head.x, voice.mouth.y() - head.y,
                                              voice.mouth.z() - head.z));
    }
    return places;
}

}  // namespace vw::voice
