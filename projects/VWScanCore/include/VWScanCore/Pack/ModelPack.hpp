#pragma once

#include <VWScanCore/Pack/Pixels.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace vw::scan {

/// The pictures of a model, painted on a few pages, and for each material where to find them.
/// VWMaterial is the same for the graphics chip.
struct ModelPack {
    /// Where a picture is. Corner and size are shares of the page, of 65535.
    struct Place {
        static constexpr std::uint16_t kNone = 65535;
        static constexpr std::uint16_t kWhole = 65535;

        /// In `pages`, or kNone.
        std::uint16_t page = kNone;
        std::array<std::uint16_t, 2> corner{};
        /// kWhole when it has the page for itself; only then it may repeat.
        std::array<std::uint16_t, 2> size{kWhole, kWhole};

        bool operator==(const Place&) const = default;
    };

    enum class Solidity : std::uint8_t {
        kSolid,
        kCut,
        kSeeThrough,
    };

    struct Material {
        Place color;
        Place slope;
        Place mixed;
        Solidity solidity = Solidity::kSolid;
        bool has_two_sides = false;
        float cut_below = 0.0F;
        float roughness = 1.0F;
        float metal = 0.0F;
        /// Amounts of light, and how solid it is.
        std::array<float, 4> tint{1.0F, 1.0F, 1.0F, 1.0F};
        std::array<float, 3> glow{};
    };

    struct Page {
        bool is_color = true;
        /// The page and all its halved sizes.
        std::vector<Pixels> sizes;
    };

    std::vector<Page> pages;
    /// As many as the model has.
    std::vector<Material> materials;
    /// How much of all pages shows a picture that is used.
    double used_share = 0;
};

}  // namespace vw::scan
