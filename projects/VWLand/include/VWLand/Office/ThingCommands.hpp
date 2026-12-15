#pragma once

#include <VWLand/Office/Commands.hpp>
#include <VWLand/Things/ThingRules.hpp>

namespace vw::land {

/// What people do with things on land.
class ThingCommands {
public:
    using Result = Commands::Result;

    explicit ThingCommands(const Commands& base)
        : base_(base),
          permissions_(base.books.land, base.books.regions, base.books.people, base.books.access),
          rules_(base.books.land, base.books.people, base.books.things, permissions_, base.things) {}

    // The rules look at the permissions.
    ThingCommands(const ThingCommands&) = delete;
    ThingCommands& operator=(const ThingCommands&) = delete;

    /// The new thing is the only one in the changes. `highest_metres` is how far its highest
    /// corner is above the ground under its middle.
    [[nodiscard]] Result place(const CityPlace& city, const things::ThingForm& form,
                               const things::ThingPose& pose, float highest_metres) const;
    [[nodiscard]] Result place_held(
        const CityPlace& city, const things::ThingForm& form, const things::ThingPose& pose,
        float highest_metres, things::Hold hold, bool interactable = false,
        things::CollisionShape collision = things::CollisionShape::Auto) const;
    [[nodiscard]] Result change(ThingId id, const things::ThingForm& form,
                                const things::ThingPose& pose, float highest_metres) const;
    [[nodiscard]] Result change_held(
        ThingId id, const things::ThingForm& form, const things::ThingPose& pose,
        float highest_metres, things::Hold hold, bool interactable = false,
        things::CollisionShape collision = things::CollisionShape::Auto) const;
    /// One's own is gone for good. Something of another person is sent home to them.
    [[nodiscard]] Result remove(ThingId id) const;

private:
    Commands base_;
    PermissionResolver permissions_;
    ThingRules rules_;
};

}  // namespace vw::land
