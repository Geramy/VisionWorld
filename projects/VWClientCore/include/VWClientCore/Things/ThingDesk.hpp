#pragma once

#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Things/BuildHistory.hpp>
#include <VWClientCore/Things/OwnChanges.hpp>
#include <VWClientCore/Things/ThingGrip.hpp>
#include <VWClientCore/Things/ThingRest.hpp>
#include <VWClientCore/Things/ThingsLink.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/World/Scene.hpp>

#include <functional>
#include <optional>
#include <string>

namespace vw::client {

/// What the player builds by hand. They see it at once; everyone else when the server has
/// stored it, which is after the hand lets go.
class ThingDesk {
public:
    /// A sentence for the player, in English.
    using Tell = std::function<void(std::string)>;

    struct Scene {
        RoomPlacement room;
        HeadPose head;
        /// All places are measured in it.
        client::Scene scene;
        ThingRest::Ground ground{};
    };

    /// `link` must outlive this.
    ThingDesk(ThingsLink& link, Tell tell) : link_(link), tell_(std::move(tell)) {}

    /// Puts a new thing on the ground at `spot`, which lies in that city. `yaw` counts from the
    /// city's own north.
    void place(const wire::WorldPosition& spot, const land::CityPlace& city, const things::ThingForm& form,
               float yaw = 0.0F);
    void remove(ThingId id);
    /// `change` gets its form.
    template <typename Change>
    void reform(ThingId id, const Change& change) {
        if (const auto thing = find(id)) {
            auto after = thing->thing;
            change(after.form);
            replace(*thing, after);
        }
    }
    /// Switches whether a thing is solid, physical or phantom.
    void set_hold(ThingId id, things::Hold hold) {
        if (const auto thing = find(id)) {
            auto after = thing->thing;
            after.hold = hold;
            replace(*thing, after);
        }
    }
    /// Switches whether players can physically interact with / grab this thing.
    void set_interactable(ThingId id, bool interactable) {
        if (const auto thing = find(id)) {
            auto after = thing->thing;
            after.interactable = interactable;
            replace(*thing, after);
        }
    }
    /// Switches how this thing collides (Auto/Mesh vs Bounding Box).
    void set_collision(ThingId id, things::CollisionShape collision) {
        if (const auto thing = find(id)) {
            auto after = thing->thing;
            after.collision = collision;
            replace(*thing, after);
        }
    }
    /// Directly sets pose (position + rotation) for Edit Mode numeric controls.
    void set_pose(ThingId id, const things::ThingPose& pose) {
        if (const auto thing = find(id)) {
            auto after = thing->thing;
            after.pose = pose;
            replace(*thing, after);
        }
    }
    /// Undoes what the player did last, once the server has answered that. Again for the one
    /// before.
    void take_back();
    /// From now on the hand that clicks holds it whenever it pinches, until it only taps.
    void take(ThingId id, GripWay way);
    void let_go() { held_.reset(); }

    /// Call it once a frame, before options and walking read the hands.
    void update(PinchClaims& claims, const Scene& scene, float seconds);

    [[nodiscard]] const ThingsMoment& moment() const { return moment_; }
    [[nodiscard]] bool is_holding() const { return held_.has_value(); }

private:
    /// In a hand that pinches, or waiting for it.
    struct Held {
        struct Pinched {
            Pinch pinch;
            ThingGrip grip;
            /// As it is in the hand now.
            things::Thing thing;
            /// It lay on something, so it follows what is below until the hand lifts it.
            bool lay = false;
            float seconds = 0.0F;
            bool has_moved = false;
        };

        CityThing thing;
        GripWay way{};
        std::optional<Pinched> pinched{};
        float idle_seconds = 0.0F;
    };

    /// A pinch that is as short and as still as this is a tap.
    static constexpr float kTapSeconds = 0.35F;
    static constexpr float kStillMetres = 0.015F;
    /// A hand that moves something to the side also goes up and down by about this much.
    static constexpr float kLiftMetres = 0.06F;
    /// Nobody holds a thing for ever that they forgot about.
    static constexpr float kPatienceSeconds = 20.0F;

    [[nodiscard]] std::optional<CityThing> find(ThingId id) const;
    void replace(const CityThing& thing, const things::Thing& after);
    /// Returns the number of the question. Empty when the server is asked too much already.
    std::optional<std::uint32_t> ask(const OwnChanges::Change& change);
    void hear();
    void undo_newest();
    void hold(PinchClaims& claims, const Scene& scene, float seconds);
    void begin(const Pinch& pinch, const Scene& scene);
    void drag(const Pinch& pinch, const Scene& scene, float seconds);
    /// A thing in the hand that went so far, lying on what is below it unless it was lifted.
    [[nodiscard]] things::Thing carried(const avatar::Vector3& hand) const;
    /// The hand has opened.
    void release();

    ThingsLink& link_;
    Tell tell_;
    KnownThings::Squares squares_;
    KnownThings::Owners owners_;
    PersonId player_{};
    OwnChanges changes_;
    BuildHistory history_;
    /// How many steps the player still wants to take back.
    int steps_back_ = 0;
    ThingRest::Ground ground_;
    std::optional<Held> held_;
    ThingsMoment moment_;
};

}  // namespace vw::client
