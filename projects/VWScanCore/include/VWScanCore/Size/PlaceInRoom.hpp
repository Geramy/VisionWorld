#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <cstddef>
#include <optional>
#include <span>

namespace vw::scan {

/// A camera that the rebuilt model and the room both know.
struct KnownCamera {
    /// In the units and axes of the model.
    avatar::Vector3 in_model;
    /// In metres, y up.
    avatar::Vector3 in_room;
};

/// Brings a model made from pictures to the place and size of the real thing.
struct PlaceInRoom {
    float metres_per_unit = 1.0F;
    avatar::Rotation turn;
    avatar::Vector3 position;
    /// How far the usual camera is from where it should be, in metres.
    float usual_error = 0.0F;

    [[nodiscard]] avatar::Vector3 to_room(const avatar::Vector3& in_model) const {
        return turn.turn(in_model) * metres_per_unit + position;
    }
    /// The way up, as the model has it.
    [[nodiscard]] avatar::Vector3 up_in_model() const {
        return turn.inverse().turn({0.0F, 1.0F, 0.0F});
    }
};

/// Nothing when the cameras are too few, too close together or do not agree.
[[nodiscard]] std::optional<PlaceInRoom> find_place(std::span<const KnownCamera> cameras);

}  // namespace vw::scan
