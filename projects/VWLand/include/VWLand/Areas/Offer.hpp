#pragma once

#include <VWShared/Land/LandOwner.hpp>

#include <cstdint>
#include <optional>

namespace vw::land {

/// Marks land as for sale. Paying for it belongs to the marketplace.
struct Offer {
    static constexpr std::int64_t kMaxCredits = 1'000'000'000;

    [[nodiscard]] bool operator==(const Offer&) const = default;

    std::int64_t credits = 0;
    /// Empty when anyone may buy it.
    std::optional<LandOwner> buyer;
};

}  // namespace vw::land
