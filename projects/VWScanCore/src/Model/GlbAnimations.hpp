#pragma once

#include "GlbData.hpp"
#include "GlbPlace.hpp"

#include <VWScanCore/Model/Model.hpp>
#include <VWShared/Avatar/Rotation.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace vw::scan {

/// Reads glTF node animations into `Model::animations` keyed by 1-based named part IDs.
class GlbAnimations {
public:
    struct NodeRest {
        std::uint8_t part = 0;
        GlbPlace parent;
        std::array<float, 3> translation{0.0F, 0.0F, 0.0F};
        avatar::Rotation rotation{};
    };

    static constexpr std::size_t kMaxAnimations = 32;
    static constexpr std::size_t kMaxKeyframes = 2048;

    static void read(const GlbData& data,
                     const std::unordered_map<std::size_t, NodeRest>& nodes, Model& model);
};

}  // namespace vw::scan
