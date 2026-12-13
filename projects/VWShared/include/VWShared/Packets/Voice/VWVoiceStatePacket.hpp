#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <set>
#include <utility>

namespace vw::packets {

/// How a player wants to speak and hear. Before the first one their microphone is off, and
/// they get no voices.
class VWVoiceStatePacket : public IVWTcpPacket<VWVoiceStatePacket> {
public:
    static constexpr PacketId kId = PacketId::VoiceState;

    struct State {
        bool operator==(const State&) const = default;

        bool is_microphone_on = false;
        /// Only when nobody on the way can listen.
        bool takes_voices = false;
        /// Neighbours whom the player does not want to hear, Neighbour::kMost at most.
        std::set<PlayerId> muted{};
    };

    explicit VWVoiceStatePacket(State state) : state_(std::move(state)) {}

    [[nodiscard]] const State& state() const { return state_; }

private:
    friend class IVWPacket<VWVoiceStatePacket>;

    [[nodiscard]] static std::optional<VWVoiceStatePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    State state_;
};

}  // namespace vw::packets
