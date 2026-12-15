#pragma once

#include <VWClientCore/Loose/DeviceLand.hpp>
#include <VWClientCore/Loose/LooseHands.hpp>
#include <VWClientCore/Loose/LooseLink.hpp>
#include <VWClientCore/Loose/LooseView.hpp>
#include <VWClientCore/Loose/OwnThings.hpp>
#include <VWClientCore/Movement/HandPlaces.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Globe/Place.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// The loose things this player holds, worked out on the device so that nothing waits for the
/// connection. It runs the same 30 Hz physics as the server, stands on the land the device has,
/// claims hand pinches near free loose things, and feeds the renderer merged poses.
class LoosePlay {
public:
    using Hand = loose::Hand;
    using Hands = OwnThings<DeviceLand>::Hands;

    /// Reach radius around a pinching hand when picking up a free loose thing or cockpit control.
    static constexpr float kGrabReachMetres = 0.55F;

    /// `link` must outlive this.
    explicit LoosePlay(LooseLink& link) : link_(link) {}

    /// The player this device is. Until then nothing is held, as there is no one to hold it.
    void become(PlayerId who) {
        if (who_ == who) {
            return;
        }
        who_ = who;
        terrain_ = nullptr;
        own_ = std::make_unique<OwnThings<DeviceLand>>(who, DeviceLand{&terrain_});
        pinch_numbers_ = {};
        elapsed_ = 0.0F;
        shown_.clear();
    }

    /// The land the device has now, or null before any has arrived.
    void have_land(const TerrainMap* land) { terrain_ = land; }

    /// One frame from the device. Claims pinches near free loose things when not paused.
    void step_loose(PlayerId who, const TerrainMap* land, const std::optional<PlayerStance>& stance,
                    const HandPlaces* places, const RoomPlacement& room, const Scene& scene,
                    float seconds, PinchClaims* claims = nullptr, bool is_paused = false) {
        become(who);
        if (land != nullptr) {
            have_land(land);
        }
        if (!stance || !places) {
            return;
        }
        const auto hands = loose_hands(*places, room, scene);
        if (!hands) {
            return;
        }
        if (claims != nullptr) {
            watch_pinches(*claims, *hands, is_paused);
        }
        update(loose_feet(*stance, room, scene), *hands, seconds);
    }

    /// Attempts to pick up `thing` with `hand`. False if unknown, already held, or hand busy.
    bool grab(Hand hand, physics::BodyId thing, const HandPlace& at) {
        return own_ && has_view_ && own_->take(hand, thing, at, view_);
    }

    /// Lets go of whatever `hand` is holding, keeping the hand's velocity.
    void release(Hand hand, const HandPlace& at) {
        if (own_) {
            own_->let_go(hand, at);
        }
    }

    /// Closest unheld loose thing within `reach_metres` of `point`, if any.
    [[nodiscard]] std::optional<physics::BodyId> nearest_free(
        const globe::Place& point, float reach_metres = kGrabReachMetres) const {
        if (!has_view_) {
            return std::nullopt;
        }
        const double max_sq = static_cast<double>(reach_metres) * reach_metres;
        double best_sq = max_sq;
        std::optional<physics::BodyId> best;
        for (const auto& item : view_.things()) {
            if (item.holder) {
                continue;
            }
            const auto d = item.place - point;
            const double dist_sq = d.x * d.x + d.y * d.y + d.z * d.z;
            if (dist_sq <= best_sq) {
                best_sq = dist_sq;
                best = item.thing;
            }
        }
        return best;
    }

    /// Watches hand pinches to grab/release nearby loose things without blocking other UI.
    void watch_pinches(PinchClaims& claims, const Hands& hands, bool is_paused = false) {
        if (!own_ || !has_view_) {
            return;
        }
        const auto handle_hand = [&](Hand hand, std::size_t idx, client::Hand match) {
            const auto active = find_pinch(claims.claimed(), pinch_numbers_[idx]);
            if (pinch_numbers_[idx] != 0) {
                if (is_paused || !active || !own_->thing_in(hand)) {
                    release(hand, hands[idx]);
                    pinch_numbers_[idx] = 0;
                }
                return;
            }
            if (is_paused || own_->thing_in(hand)) {
                return;
            }
            const auto pinch = find_hand_pinch(claims.unclaimed(), match);
            if (!pinch || pinch->area != 0) {
                return;
            }
            if (const auto target = nearest_free(hands[idx].place)) {
                if (grab(hand, *target, hands[idx])) {
                    claims.claim(pinch->number, "loose");
                    pinch_numbers_[idx] = pinch->number;
                }
            }
        };
        handle_hand(Hand::Left, 0, client::Hand::Left);
        handle_hand(Hand::Right, 1, client::Hand::Right);
    }

    /// Once a frame: advances interpolation, ticks own physics at 30 Hz, and updates shown poses.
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
        const float dt = std::max(0.0F, seconds);
        view_.advance(dt);
        constexpr float kStep = loose::LooseWorld<DeviceLand>::kTickSeconds;
        // Allow small float rounding (e.g. 3 * (1/90)) to trigger the 30 Hz tick cleanly.
        elapsed_ += dt;
        int steps = 0;
        while (elapsed_ + 1e-5F >= kStep && steps < 2) {
            elapsed_ = std::max(0.0F, elapsed_ - kStep);
            const auto word = own_->tick(feet, hands, view_);
            for (const auto& grip : word.grips) {
                link_.grab(grip);
            }
            if (word.hands) {
                link_.hands(*word.hands);
            }
            ++steps;
        }
        if (elapsed_ > kStep) {
            elapsed_ = kStep;
        }
        own_->advance(dt, std::clamp(elapsed_ / kStep, 0.0F, 1.0F));
        rebuild_shown(hands);
    }

    /// What the server has told of the loose things. False before the first word.
    [[nodiscard]] bool has_view() const { return has_view_; }
    [[nodiscard]] const LooseView& view() const { return view_; }
    /// Poses to draw this frame: locally predicted for own held/thrown things, interpolated otherwise.
    [[nodiscard]] std::span<const ShownThing> shown() const { return shown_; }

private:
    void rebuild_shown(const Hands& hands) {
        shown_.clear();
        shown_.reserve(view_.things().size());
        for (auto item : view_.things()) {
            if (const auto mine = own_->shown(item.thing, hands)) {
                item.place = mine->place;
                item.turn = mine->turn;
            }
            shown_.push_back(item);
        }
    }

    [[nodiscard]] static std::optional<Pinch> find_pinch(const HeldPinches& held, std::uint32_t num) {
        if (num == 0) {
            return std::nullopt;
        }
        if (held.walking && held.walking->number == num) {
            return held.walking;
        }
        if (held.other && held.other->number == num) {
            return held.other;
        }
        return std::nullopt;
    }

    [[nodiscard]] static std::optional<Pinch> find_hand_pinch(const HeldPinches& held, client::Hand hand) {
        if (held.other && held.other->hand == hand) {
            return held.other;
        }
        if (held.walking && held.walking->hand == hand) {
            return held.walking;
        }
        return std::nullopt;
    }

    LooseLink& link_;
    std::optional<PlayerId> who_;
    const TerrainMap* terrain_ = nullptr;
    std::unique_ptr<OwnThings<DeviceLand>> own_;
    LooseView view_;
    bool has_view_ = false;
    float elapsed_ = 0.0F;
    std::array<std::uint32_t, 2> pinch_numbers_{};
    std::vector<ShownThing> shown_;
};

}  // namespace vw::client
