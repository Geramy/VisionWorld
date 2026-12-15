#pragma once

#include <VWClient/Debug/MicrophoneLog.hpp>
#include <VWClient/Debug/ScriptedMicrophone.hpp>
#include <VWClient/Voice/VoiceDevice.hpp>
#include <VWClient/Voice/VoiceLink.hpp>
#include <VWClientCore/Neighbours/NeighbourLink.hpp>
#include <VWClientCore/Neighbours/ServedPeerLink.hpp>
#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWVoice/Exchange/VoiceExchange.hpp>
#include <VWVoice/Microphone/MicrophoneSwitch.hpp>
#include <VWVoice/Microphone/SoundKeeper.hpp>
#include <VWVoice/People/HeardPlaces.hpp>

#include <memory>
#include <mutex>
#include <span>
#include <stop_token>
#include <thread>
#include <vector>

namespace vw::client {

/// Lets the player talk with the people nearby, and shares how everybody holds head and
/// hands. The microphone is off until they press the button, and loudspeakers are only in
/// use while somebody is near.
class TalkDesk {
public:
    /// `link` must outlive it. Adds what the player can do about voices to `options`.
    TalkDesk(VoiceLink& link, std::shared_ptr<NeighbourLink> neighbours, OptionList& options);

    /// Call once a frame on the drawing thread, with everybody as they are drawn.
    void update(std::span<const AvatarPose> people, const HeadPose& head,
                const RoomPlacement& room);

    /// Call it on the same thread as often as there is something new, in any world. Only the
    /// newest goes out, and to whom depends on where people were at the last update().
    void show_pose(const packets::VWPosePacket& pose) { exchange_.poses().show(pose, metres_); }
    /// What came from others since the last call, oldest first.
    [[nodiscard]] std::vector<voice::PoseExchange::Heard> take_poses() {
        return exchange_.poses().take();
    }

    /// How loud somebody speaks at this moment, from 0 to 1.
    [[nodiscard]] float loudness_of(PlayerId player) const {
        return exchange_.conversation().loudness_of(player);
    }

private:
    /// What the sound device is needed for.
    enum class Need { Nothing, Loudspeakers, Microphone };

    /// The voices' own thread, as the sound device may keep one waiting for a second.
    void run(const std::stop_token& stop);
    void follow_neighbours();
    void follow_player(TimePoint now);
    void press(const voice::MicrophoneSwitch::Moment& moment, TimePoint now);
    /// Whether the microphone is on.
    void tell_all();
    /// The same to the player, and how loud it is.
    void tell_player(TimePoint now);
    [[nodiscard]] voice::MicrophoneSwitch::Moment moment() const;
    [[nodiscard]] Need need(TimePoint now) const;
    void tend_device(TimePoint now);
    void use_device(Need wanted, TimePoint now);
    /// The player did not want it, so the microphone stays off until they press again.
    void lose_device(TimePoint now);
    void release_device();
    /// The short sounds that tell that the microphone is on or off.
    void chime();
    void add_companion_options(OptionList& options, VoiceLink& link);

    VoiceLink& link_;
    std::shared_ptr<NeighbourLink> neighbours_;
    voice::VoiceExchange<ServedPeerLink> exchange_;
    VoiceDevice device_;
    voice::SoundKeeper<VoiceDevice> keeper_;
    LatestValue<voice::HeardPlaces> places_;
    /// Only the drawing thread uses this.
    voice::PoseExchange::Distances metres_;

    /// Only the voices' thread uses these.
    voice::MicrophoneSwitch switch_;
    ScriptedMicrophone script_;
    MicrophoneLog log_;
    /// Whether the player has heard that the microphone is on.
    bool has_chimed_ = false;
    bool has_asked_ = false;
    bool has_neighbours_ = false;
    Need used_for_ = Need::Nothing;
    TimePoint next_try_{};
    TimePoint chimes_until_{};
    std::unique_lock<std::mutex> using_device_{link_.device, std::defer_lock};

    /// Last, so it stops before the rest goes away.
    std::jthread thread_;
};

}  // namespace vw::client
