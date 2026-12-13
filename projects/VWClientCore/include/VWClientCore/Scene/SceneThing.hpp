#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <cstdint>

namespace vw::client {

/// Something to draw, as the list of drawn things gets it.
struct SceneThing {
    /// From SceneModels::add.
    std::uint32_t model = 0;
    /// Metres from the corner of its cell.
    avatar::Vector3 place;
    avatar::Rotation turn;
    avatar::Vector3 size{1.0F, 1.0F, 1.0F};
    /// Both are handed on to the shader as they are.
    std::uint32_t record = 0;
    std::uint32_t color = 0xFF'FF'FF;
};

}  // namespace vw::client
