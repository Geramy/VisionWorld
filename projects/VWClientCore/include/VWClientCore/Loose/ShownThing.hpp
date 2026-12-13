#pragma once

#include <VWPhysics/Core/Handles.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Globe/Place.hpp>

#include <optional>

namespace vw::client {

/// A loose thing as it is to be drawn in this frame.
struct ShownThing {
    physics::BodyId thing{};
    physics::KindId kind{};
    globe::Place place;
    physics::Turn turn;
    std::optional<PlayerId> holder;
};

}  // namespace vw::client
