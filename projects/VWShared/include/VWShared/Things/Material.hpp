#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace vw::things {

/// What a thing is made of. Values are stored: never reuse or renumber one.
enum class Material : std::uint8_t {
    Stone = 1,
    Wood = 2,
    Metal = 3,
    Glass = 4,
    Rubber = 5,
    Ice = 6,
    Cloth = 7,
};

/// How a material behaves. Only its number is stored, so these can change at any time.
struct MaterialFacts {
    Material material{};
    std::string_view name;
    /// Kilograms in a cubic metre.
    float density = 1'000.0F;
    float friction = 0.5F;
    /// How much of its speed a thing keeps when it hits something, from 0 to 1.
    float bounce = 0.0F;
};

inline constexpr std::array kMaterials{
    MaterialFacts{Material::Stone, "stone", 2'400.0F, 0.7F, 0.1F},
    MaterialFacts{Material::Wood, "wood", 600.0F, 0.5F, 0.3F},
    MaterialFacts{Material::Metal, "metal", 7'800.0F, 0.4F, 0.1F},
    MaterialFacts{Material::Glass, "glass", 2'500.0F, 0.3F, 0.1F},
    MaterialFacts{Material::Rubber, "rubber", 1'100.0F, 1.0F, 0.8F},
    MaterialFacts{Material::Ice, "ice", 917.0F, 0.05F, 0.1F},
    MaterialFacts{Material::Cloth, "cloth", 300.0F, 0.8F, 0.0F},
};

/// Null for a number that is no material.
[[nodiscard]] constexpr const MaterialFacts* facts_of(Material material) {
    for (const auto& facts : kMaterials) {
        if (facts.material == material) {
            return &facts;
        }
    }
    return nullptr;
}

}  // namespace vw::things
