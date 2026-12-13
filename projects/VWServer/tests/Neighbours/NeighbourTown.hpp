#pragma once

#include "../Ownership/LandTown.hpp"

#include <VWServer/Neighbours/NeighbourDesk.hpp>

#include <cstddef>
#include <vector>

namespace vw::server {

/// Ann and Bob stand together, Cat is far away.
class NeighbourTown : public LandTown {
protected:
    void SetUp() override {
        LandTown::SetUp();
        for (const auto peer : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(enter(peer));
        }
        stand(kCat, moved_by(kSpawn, {100, 0, 0}));
        talk();
        wish(kCat, {});
        look();
    }

    void look() {
        now_ += std::chrono::seconds{1};
        neighbours_.step(transport_, sessions_, desk_->books().people, now_);
    }

    /// Switches both microphones on.
    void talk() {
        for (const auto peer : {kAnn, kBob}) {
            wish(peer, {.is_microphone_on = true, .takes_voices = true, .muted = {}});
        }
    }
    void wish(PeerId peer, const packets::VWVoiceStatePacket::State& state) {
        neighbours_.hear(*sessions_.find(peer), packets::VWVoiceStatePacket{state});
    }
    void befriend() {
        ask(kAnn, land::AskFriend{person(kBob)});
        ask(kBob, land::AskFriend{person(kAnn)});
        ASSERT_TRUE(desk_->books().people.are_friends(person(kAnn), person(kBob)));
    }
    /// Whether one voice gets from Ann to Bob.
    bool is_heard() {
        const auto before = heard(kBob).passed_on.size();
        pass_on(kAnn, kBob);
        return heard(kBob).passed_on.size() > before;
    }

    void pass_on(PeerId from, PeerId to, std::size_t count = 1) {
        for (std::size_t i = 0; i < count; ++i) {
            neighbours_.pass_on(transport_, *sessions_.find(from),
                                packets::VWPassOnPacket{player(to), kVoice}, now_);
        }
    }

    [[nodiscard]] PlayerId player(PeerId peer) { return sessions_.find(peer)->player(); }
    [[nodiscard]] const std::vector<PlayerId>& neighbours(PeerId peer) {
        return heard(peer).neighbours;
    }

    const ByteBuffer kVoice = ByteBuffer(10, static_cast<std::byte>(packets::PacketId::Voice));
    NeighbourDesk neighbours_{WorldRules{}};
};

}  // namespace vw::server
