#pragma once

#include <VWClientCore/Movement/Footing.hpp>
#include <VWClientCore/Options/Sightline.hpp>
#include <VWClientCore/Options/Target.hpp>
#include <VWClientCore/Things/ThingSight.hpp>
#include <VWClientCore/Things/ThingWords.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <optional>
#include <span>
#include <string>

namespace vw::client {

/// Finds what the player looks at: the nearest person, thing or piece of ground.
template <typename Ground>
class TargetFinder {
public:
    static constexpr float kFurthestMetres = 2000.0F;
    static constexpr float kPersonMetres = 1.8F;

    /// `ground` must outlive this.
    explicit TargetFinder(const Ground& ground) : ground_(ground) {}

    /// Everything is in `scene`.
    [[nodiscard]] Target find(const Sightline& look, std::span<const AvatarPose> people,
                              const Scene& scene, const ThingsMoment& things = {},
                              std::span<const ShownThing> loose = {},
                              const loose::ModelMeshBank* meshes = nullptr) const {
        const auto ground = meet_ground(look);
        const AvatarPose* person = nullptr;
        auto nearest = ground.value_or(kFurthestMetres);
        const auto thing = ThingSight::nearest(look, scene, things, nearest, loose, meshes);
        if (thing) {
            nearest = thing->metres;
        }
        for (const auto& candidate : people) {
            if (candidate.companion == CompanionRole::Other) {
                continue;
            }
            const auto metres = meet_person(look, candidate);
            if (metres >= 0.0F && metres < nearest) {
                person = &candidate;
                nearest = metres;
            }
        }
        if (person != nullptr) {
            const auto ability = person->companion == CompanionRole::Own ? Ability::Companion : Ability::Person;
            return {.abilities = {ability},
                    .place = scene.at(person->offset),
                    .metres_away = nearest,
                    .player = person->player,
                    .name = person->name,
                    .companion = person->companion};
        }
        if (thing) {
            return {.abilities = {Ability::Thing},
                    .place = scene.at(look.at(nearest)),
                    .metres_away = nearest,
                    .name = std::string{name_of(thing->thing.thing.form.shape)},
                    .thing = thing->thing.thing.id,
                    .is_own_thing = things.is_own(thing->thing.thing),
                    .owner = thing->thing.thing.owner,
                    .owner_name = things.owner_name(thing->thing.thing),
                    .has_material = !thing->thing.thing.form.model,
                    .thing_hold = thing->thing.thing.hold,
                    .is_interactable = thing->thing.thing.interactable,
                    .part_id = thing->part_id,
                    .part_name = thing->part_name};
        }
        if (!ground) {
            return {};
        }
        return {.abilities = {Ability::Ground},
                .place = scene.at(look.at(*ground)),
                .metres_away = *ground,
                .can_stand = can_stand(look.at(*ground))};
    }

private:
    [[nodiscard]] static float meet_person(const Sightline& look, const AvatarPose& person) {
        // Eyes are about a degree off, which matters far away.
        constexpr float kHalfWidthMetres = 0.35F;
        constexpr float kEyeError = 0.02F;
        const auto roughly = look.at(0.0F);
        const auto away = std::hypot(person.offset.x() - roughly.x(), person.offset.z() - roughly.z());
        // People arrive in the same place, so someone can stand where the player does.
        if (away < kHalfWidthMetres * person.scale) {
            return -1.0F;
        }
        return look.meets(person.offset, kPersonMetres * person.scale,
                          kHalfWidthMetres * person.scale + kEyeError * away);
    }

    /// Walks along the look until it is below the ground. Empty when it meets the
    /// sky, or land that has not arrived.
    [[nodiscard]] std::optional<float> meet_ground(const Sightline& look) const {
        constexpr float kFirstStep = 0.25F;
        constexpr float kGrowth = 0.02F;
        float above = 0.0F;
        for (float metres = 0.0F; metres < kFurthestMetres;
             metres += std::max(kFirstStep, metres * kGrowth)) {
            const auto point = look.at(metres);
            const auto ground = ground_.at(point.x(), point.z());
            if (!ground.is_known) {
                return std::nullopt;
            }
            if (point.y() <= std::max(ground.height, ground_.water_at(point.x(), point.z()))) {
                return narrow(look, above, metres);
            }
            above = metres;
        }
        return std::nullopt;
    }

    [[nodiscard]] float narrow(const Sightline& look, float above, float below) const {
        constexpr int kHalvings = 12;
        for (int i = 0; i < kHalvings; ++i) {
            const auto middle = (above + below) / 2;
            const auto point = look.at(middle);
            const auto surface =
                std::max(ground_.at(point.x(), point.z()).height, ground_.water_at(point.x(), point.z()));
            (point.y() > surface ? above : below) = middle;
        }
        return below;
    }

    [[nodiscard]] bool can_stand(const wire::Vec3& place) const {
        const auto ground = ground_.at(place.x(), place.z());
        return ground.height >= ground_.water_at(place.x(), place.z()) - kSwimmersDepthMetres &&
               std::hypot(ground.rise_x, ground.rise_z) <= Footing<Ground>::kMaxSlope;
    }

    const Ground& ground_;
};

}  // namespace vw::client
