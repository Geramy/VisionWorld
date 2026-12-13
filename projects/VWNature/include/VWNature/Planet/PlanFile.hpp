#pragma once

#include <VWNature/Planet/KeptPlan.hpp>
#include <VWNature/Planet/PlanetPlan.hpp>

#include <compare>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::nature {

/// The plan of the planet as bytes. Where they are kept is for others to know.
struct PlanFile {
    /// Tells plans apart. Who has another one than the server has other ground.
    struct Mark {
        [[nodiscard]] auto operator<=>(const Mark&) const = default;

        /// Goes up whenever the same plan gives other ground than before.
        std::uint32_t recipe = 0;
        /// Of all bytes that follow the head.
        std::uint64_t check = 0;
    };

    static constexpr std::uint32_t kRecipe = 2;

    /// Rounds what it writes: heights to a quarter of a metre near the sea and to a metre
    /// further up.
    [[nodiscard]] static std::vector<std::byte> write(const PlanetPlan& plan);

    /// Both throw std::runtime_error for bytes that are no plan, or a damaged one.
    [[nodiscard]] static KeptPlan read(std::span<const std::byte> bytes);
    [[nodiscard]] static Mark mark(std::span<const std::byte> bytes);
};

}  // namespace vw::nature
