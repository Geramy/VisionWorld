#pragma once

#include <cstdint>

namespace vw::physics {

/// Numbers for what the game registers. The game chooses them, so they are the same on the
/// server and on every headset and can be sent and stored. Never reuse or renumber one.
enum class MaterialId : std::uint16_t {};
enum class ShapeId : std::uint16_t {};
enum class KindId : std::uint16_t {};

/// The place of a registered part in the order of a step, lowest first.
enum class PartId : std::uint16_t {};

/// One thing in the world. The server chooses it.
enum class BodyId : std::uint32_t {};
/// Stands for the ground where an event names two things that touched.
inline constexpr BodyId kGround{0xFFFF'FFFF};

}  // namespace vw::physics
