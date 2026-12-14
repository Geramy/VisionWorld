#pragma once

#include <VWClientCore/Loose/DeviceLand.hpp>
#include <VWClientCore/Loose/LooseLink.hpp>
#include <VWClientCore/Loose/LooseView.hpp>
#include <VWClientCore/Loose/OwnThings.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWShared/Globe/Place.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <algorithm>
#include <array>

namespace vw::client {

/// The loose things this player holds, worked out on the device so that nothing waits for the
/// connection. It runs the same physics as the server, stands on the land the device has, and
/// sends what the hands do to the server through the link. The server's word corrects it.
class LoosePlay {
public:
    using Hand = loose::Hand;
    using Hands = OwnThings<DeviceLand>::Hands;

    /// `link` must outlive this. The land is given as it arrives.
    explicit LoosePlay(PlayerId who, LooseLink& link)
        : link_(link), own_(who, DeviceLand{}) {}

    /// The land the device has now, or null before any has arrived.
    void have_land(const TerrainMap* land) { land_.set_land(land); }

    /// Once a frame. `feet` is where the player stands in the world, `hands` where their hands
    /// are, and `seconds` since the last call. It works the world on and tells the link what the
    /// hands did.
    void update(const globe::Place& feet, const Hands& hands, float seconds) {
        if (const auto* fresh = link_.take_view()) {
            view_ = *fresh;
            has_view_ = true;
        }
        if (!has_view_) {
            return;
        }
        view_.advance(seconds);
        // The world works out 30 steps a second; between them the held things go with the hand.
        const auto word = own_.tick(feet, hands, view_);
        for (const auto& grip : word.grips) {
            link_.grab(grip);
        }
        if (word.hands) {
            link_.hands(*word.hands);
        }
        own_.advance(seconds, share(seconds));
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
    DeviceLand land_;
    OwnThings<DeviceLand> own_;
    LooseView view_;
    bool has_view_ = false;
};

}  // namespace vw::client
