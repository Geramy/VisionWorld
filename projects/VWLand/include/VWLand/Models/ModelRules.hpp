#pragma once

#include <VWLand/Models/ModelWeights.hpp>

#include <chrono>
#include <cstdint>
#include <limits>

namespace vw::land {

/// What one person may import, without an end unless a world says otherwise, and how it is weighed.
struct ModelRules {
    /// Of all files together that a person brought and that are still there.
    std::uint64_t person_bytes = std::numeric_limits<std::uint64_t>::max();
    std::uint32_t per_day = std::numeric_limits<std::uint32_t>::max();
    /// What nobody uses for so long after it came is forgotten.
    std::chrono::hours unused_for{24 * 7};
    ModelWeights weights{};
};

}  // namespace vw::land
