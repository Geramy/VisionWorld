#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>
#include <VWVoice/People/Speaker.hpp>

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>
#include <set>
#include <span>
#include <utility>

namespace vw::voice {

/// Everybody whom one hears. Each person has a seat for as long as the two are neighbours.
/// Seats are fixed, so that the thread that plays sound can go through them at any time.
class Conversation {
public:
    static constexpr std::size_t kSeats = net::Neighbour::kMost;

    /// Whoever is missing here falls silent. For the thread that receives, like everything
    /// that does not say otherwise.
    void set_neighbours(std::span<const net::Neighbour> neighbours);

    /// All whom this person does not want to hear, and whom the leader of a meeting
    /// silenced. It also holds for those who are not there yet.
    void set_muted(std::set<PlayerId> players) { muted_ = std::move(players); }

    /// Takes a packet from a neighbour. Others and muted people are ignored.
    void hear(PlayerId from, const packets::VWVoicePacket& packet, TimePoint now);

    /// Who has a seat, if anybody. For any thread.
    [[nodiscard]] std::optional<PlayerId> at(std::size_t seat) const;
    /// How loud somebody is at this moment, from 0 to 1. For any thread.
    [[nodiscard]] float loudness_of(PlayerId player) const;

    /// Only the thread that plays sound may call this.
    void play(std::size_t seat, std::span<float> out, TimePoint now);

private:
    static constexpr std::size_t kNowhere = kSeats;

    struct Seat {
        std::atomic<PlayerId> player{PlayerId{}};
        Speaker speaker;
    };

    [[nodiscard]] std::size_t seat_of(PlayerId player) const;

    std::array<Seat, kSeats> seats_;
    std::set<PlayerId> muted_;
};

}  // namespace vw::voice
