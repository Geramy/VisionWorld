#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Voice/TalkDesk.hpp>
#include <VWClient/Voice/TrialSpeech.hpp>
#include <VWClient/Voice/VoiceDevice.hpp>
#include <VWClient/Voice/VoiceLink.hpp>
#include <VWClientCore/Speech/Remark.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Neighbours/LoopbackPeerLink.hpp>
#include <VWVoice/Exchange/VoiceExchange.hpp>
#include <VWVoice/Microphone/SoundKeeper.hpp>
#include <VWVoice/People/HeardPlaces.hpp>
#include <VWVoice/Trial/VoiceTrial.hpp>

#include <atomic>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace vw::client {

/// The voices of one visit: those of people, which TalkDesk looks after, and the trial, in
/// which the player talks to a figure that repeats what they say.
class VoiceDesk {
public:
    struct Scene {
        std::span<const AvatarPose> people;
        const HeadPose& head;
        const RoomPlacement& room;
        /// In the room. Empty before anybody knows.
        const std::optional<PlayerStance>& player;
        const WorldGround& ground;
    };

    /// `link` must outlive it. Adds what the player can do about voices to `options`.
    VoiceDesk(VoiceLink& link, std::shared_ptr<NeighbourLink> neighbours, OptionList& options);

    /// Call once a frame on the drawing thread, like everything else here.
    void update(const Scene& scene, std::vector<Remark> remarks);

    /// Everybody stays where they are in a scene that begins somewhere else.
    void carry(const SceneMove& move) {
        if (partner_) {
            partner_->offset = move(partner_->offset);
        }
    }

    /// Those of the last update and the partner of the trial.
    [[nodiscard]] std::span<const AvatarPose> people() const { return people_; }
    /// What people said, and the partner of the trial.
    [[nodiscard]] std::vector<Remark> take_remarks() { return std::exchange(remarks_, {}); }
    [[nodiscard]] TalkDesk& talks() { return talks_; }

private:
    void begin_trial(const Scene& scene);
    /// The voices' own thread, as the sound device may keep one waiting for a second.
    void run(const std::stop_token& stop);
    [[nodiscard]] static TrialSpeech::Sentences sentences(const std::stop_token& stop);
    void step_trial(voice::VoiceTrial& trial, TimePoint now);

    VoiceLink& link_;
    VoiceLink::LemonFace lemon_face_;
    TalkDesk talks_;
    std::shared_ptr<net::PeerStreet> street_ = std::make_shared<net::PeerStreet>();
    voice::VoiceExchange<net::LoopbackPeerLink> exchange_{
        net::LoopbackPeerLink{voice::TrialPartner::kPlayer, street_}};
    VoiceDevice device_;
    voice::SoundKeeper<VoiceDevice> keeper_;
    LatestValue<voice::HeardPlaces> places_;
    Mailbox<std::string> captions_;

    std::optional<AvatarPose> partner_;
    std::atomic<bool> is_over_{false};
    std::vector<AvatarPose> people_;
    std::vector<Remark> remarks_;

    /// Last, so it stops before the rest goes away.
    std::jthread thread_;
};

}  // namespace vw::client
