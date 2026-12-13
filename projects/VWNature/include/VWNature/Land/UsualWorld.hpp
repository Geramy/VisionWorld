#pragma once

#include <VWNature/Land/LandGenerator.hpp>

#include <cstdint>

namespace vw::nature {

/// The world that servers have unless told otherwise. The app makes the same one itself
/// while it has no server.
struct UsualWorld {
    static constexpr std::uint64_t kSeed = 1;

    /// Players start on the ground here.
    [[nodiscard]] static wire::WorldPosition start() {
        return {0, 0, wire::Vec3{512.0F, 0.0F, 512.0F}};
    }

    [[nodiscard]] static LandGenerator land() { return {kSeed, start()}; }
};

}  // namespace vw::nature
