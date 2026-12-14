#pragma once

#include <VWClientCore/Loose/DeviceLand.hpp>
#include <VWClientCore/Loose/LooseHands.hpp>
#include <VWClientCore/Loose/LooseLink.hpp>
#include <VWClientCore/Loose/LooseView.hpp>
#include <VWClientCore/Loose/OwnThings.hpp>
#include <VWClientCore/Movement/HandPlaces.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Globe/Place.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <optional>

namespace vw::client {

/// The loose things this player holds, worked out on the device so that nothing waits for the
/// connection. It runs the same physics as the server, stands on the land the device has, and
/// sends what the hands do to the server through the link. The server's word corrects it.
class LoosePlay {
public:
    using Hand = loose::Hand;
    using Hands = OwnThings<DeviceLand>::Hands;

    /// `link` must outlive this. The player is not known yet; `become()` says who it is, and
    /// the land is given as it arrives.
    explicit LoosePlay(LooseLink& link) : link_(link) {}

    /// The player this device is. Until then nothing is held, as there is no one to hold it.
    void become(PlayerId who) {
        if (who_ == who) {
            return;
        }
        who_ = who;
        own_ = std::make_unique<OwnThings<DeviceLand>>(who, DeviceLand{});
        land_.set_land(nullptr);
    }

    /// The land the device has now, or null before any has arrived.
    void have_land(const TerrainMap* land) { land_.set_land(land); }

    /// One frame from the device: who the player is, the land under them, where their feet and
    /// hands are, and the seconds since the last call. `land` and `places` are null while they
    /// have not arrived. Does nothing until the hands are tracked.
    void step_loose(PlayerId who, const TerrainMap* land, const std::optional<PlayerStance>& stance,
                    const HandPlaces* places, const RoomPlacement& room, const Scene& scene, float seconds) {
        become(who);
        if (land) {
            have_land(land);
        }
        if (!stance || !places) {
            return;
        }
        const auto hands = loose_hands(*places, room, scene);
        if (hands) {
            update(loose_feet(*stance, room, scene), *hands, seconds);
        }
    }

    /// Once a frame. `feet` is where the player stands in the world, `hands` where their hands
    /// are, and `seconds` since the last call. It works the world on and tells the link what the
    /// hands did.
    void update(const globe::Place& feet, const Hands& hands, float seconds) {
        if (!who_) {
            return;
        }
        if (const auto* fresh = link_.take_view()) {
            view_ = *fresh;
            has_view_ = true;
        }
        if (!has_view_) {
            return;
        }
        view_.advance(seconds);
        // The world works out 30 steps a second; between them the held things go with the hand.
        const auto word = own_->tick(feet, hands, view_);
        for (const auto& grip : word.grips) {
            link_.grab(grip);
        }
        if (word.hands) {
            link_.hands(*word.hands);
        }
        own_->advance(seconds, share(seconds));
    }

    /// What the server has told of the loose things, for drawing. False before the first word.
    [[nodiscard]] bool has_view() const { return has_view_; }
    [[nodiscard]] const LooseView& view() const { return view_; }

private:
    /// How far through the next step of the world this moment is, 0 to 1.
    [[nodiscard]] static float share(float seconds) {
        const auto step = loose::LooseWorld<DeviceLand>::kTickSeconds;
        return seconds <= 0.0F ? 0.0F : std::min(seconds / step, 1.0F);
    }

    LooseLink& link_;
    std::optional<PlayerId> who_;
    DeviceLand land_;
    /// Made when the player is known; empty before that, as there is nothing to hold yet.
    std::unique_ptr<OwnThings<DeviceLand>> own_;
    LooseView view_;
    bool has_view_ = false;
};

}  // namespace vw::client
