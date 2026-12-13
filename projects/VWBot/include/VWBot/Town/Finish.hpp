#pragma once

#include <VWShared/Things/Material.hpp>

#include <cstdint>

namespace vw::bot {

/// What something in the town is made of, and how it is painted.
struct Finish {
    things::Material material = things::Material::Stone;
    std::uint32_t color = 0xFF'FF'FF;

    static const Finish kPlinth;
    static const Finish kPaving;
    static const Finish kBoards;
    static const Finish kDarkWood;
    static const Finish kLightWood;
    static const Finish kTrim;
    static const Finish kGlass;
    static const Finish kIron;
    static const Finish kLamp;
    static const Finish kLeaves;
    static const Finish kWater;
    static const Finish kLinen;
};

inline constexpr Finish Finish::kPlinth{things::Material::Stone, 0x8D'88'80};
inline constexpr Finish Finish::kPaving{things::Material::Stone, 0xB9'AE'9C};
inline constexpr Finish Finish::kBoards{things::Material::Wood, 0xA8'7B'50};
inline constexpr Finish Finish::kDarkWood{things::Material::Wood, 0x6B'48'2E};
inline constexpr Finish Finish::kLightWood{things::Material::Wood, 0xC6'9C'6D};
inline constexpr Finish Finish::kTrim{things::Material::Wood, 0xEC'E6'D8};
inline constexpr Finish Finish::kGlass{things::Material::Glass, 0x6E'93'A6};
inline constexpr Finish Finish::kIron{things::Material::Rubber, 0x2E'33'38};
inline constexpr Finish Finish::kLamp{things::Material::Glass, 0xFF'DD'8A};
inline constexpr Finish Finish::kLeaves{things::Material::Cloth, 0x4F'7A'37};
inline constexpr Finish Finish::kWater{things::Material::Glass, 0x3E'8F'B8};
inline constexpr Finish Finish::kLinen{things::Material::Cloth, 0xF0'EA'DC};

}  // namespace vw::bot
