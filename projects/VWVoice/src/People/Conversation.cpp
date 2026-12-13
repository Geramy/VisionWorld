#include <VWVoice/People/Conversation.hpp>

#include <algorithm>

namespace vw::voice {

void Conversation::set_neighbours(std::span<const net::Neighbour> neighbours) {
    const auto has = [&](PlayerId player) {
        return std::ranges::find(neighbours, player, &net::Neighbour::player) != neighbours.end();
    };
    for (auto& seat : seats_) {
        if (const auto player = seat.player.load(); player != PlayerId{} && !has(player)) {
            seat.player = PlayerId{};
            seat.speaker.change_person();
        }
    }
    for (const auto& neighbour : neighbours) {
        if (neighbour.player != PlayerId{} && seat_of(neighbour.player) == kNowhere) {
            const auto free = seat_of(PlayerId{});
            if (free == kNowhere) {
                return;
            }
            seats_[free].player = neighbour.player;
        }
    }
}

void Conversation::set_muted(PlayerId player, bool is_muted) {
    if (is_muted) {
        muted_.insert(player);
    } else {
        muted_.erase(player);
    }
}

void Conversation::hear(PlayerId from, const packets::VWVoicePacket& packet, TimePoint now) {
    const auto seat = from == PlayerId{} ? kNowhere : seat_of(from);
    if (seat != kNowhere && !muted_.contains(from)) {
        seats_[seat].speaker.hear(packet, now);
    }
}

std::optional<PlayerId> Conversation::at(std::size_t seat) const {
    const auto player = seats_[seat].player.load();
    return player == PlayerId{} ? std::nullopt : std::optional{player};
}

float Conversation::loudness_of(PlayerId player) const {
    const auto seat = player == PlayerId{} ? kNowhere : seat_of(player);
    return seat == kNowhere ? 0.0F : seats_[seat].speaker.loudness();
}

void Conversation::play(std::size_t seat, std::span<float> out, TimePoint now) {
    // An empty seat plays on, so that a voice fades instead of breaking off.
    seats_[seat].speaker.play(out, now);
}

std::size_t Conversation::seat_of(PlayerId player) const {
    const auto found = std::ranges::find_if(
        seats_, [player](const Seat& seat) { return seat.player.load() == player; });
    return static_cast<std::size_t>(found - seats_.begin());
}

}  // namespace vw::voice
