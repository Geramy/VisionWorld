#pragma once

#include <cstdint>

namespace vw::land {

/// What each part of an imported file counts. It is no price: that would be made from it.
struct ModelWeights {
    std::uint32_t per_megabyte = 100;
    std::uint32_t per_thousand_triangles = 10;
    std::uint32_t per_material = 5;

    /// Rounded up once, at the end. `new_bytes` are those that were not there before.
    [[nodiscard]] constexpr std::uint64_t of(std::uint64_t new_bytes, std::uint64_t triangles,
                                             std::uint64_t materials) const {
        constexpr std::uint64_t kMegabyte = 1U << 20U;
        constexpr std::uint64_t kThousand = 1'000;
        constexpr auto kParts = kMegabyte * kThousand;
        const auto parts = new_bytes * per_megabyte * kThousand +
                           triangles * per_thousand_triangles * kMegabyte +
                           materials * per_material * kParts;
        return (parts + kParts - 1) / kParts;
    }
};

}  // namespace vw::land
