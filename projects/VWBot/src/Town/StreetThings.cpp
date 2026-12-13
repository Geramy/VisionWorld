#include <VWBot/Town/StreetThings.hpp>

#include <array>
#include <numbers>

namespace vw::bot {
namespace {

using things::Material;

constexpr auto kQuarter = std::numbers::pi_v<float> / 2.0F;

}  // namespace

void StreetThings::lantern(const Carpenter& here) {
    here.cylinder(Finish::kIron, {0.0F, 0.1F, 0.0F}, 0.34F, 0.5F);
    here.box(Finish::kIron, {0.0F, 1.6F, 0.0F}, {0.1F, 3.0F, 0.1F});
    here.box(Finish::kLamp, {0.0F, 3.3F, 0.0F}, {0.28F, 0.42F, 0.28F});
    here.cone(Finish::kIron, {0.0F, 3.62F, 0.0F}, 0.5F, 0.24F);
}

void StreetThings::bench(const Carpenter& here) {
    here.box(Finish::kLightWood, {0.0F, 0.46F, 0.0F}, {1.8F, 0.07F, 0.46F});
    here.box(Finish::kLightWood, {0.0F, 0.8F, -0.25F}, {1.8F, 0.34F, 0.06F}, Carpenter::about_x(-0.15F));
    for (const auto x : {-0.7F, 0.7F}) {
        here.box(Finish::kIron, {x, 0.16F, 0.0F}, {0.08F, 0.54F, 0.42F});
    }
}

void StreetThings::leafy_tree(const Carpenter& here, float size, std::uint32_t kind) {
    constexpr std::array<std::uint32_t, 4> kGreens{0x4C'7A'33, 0x5E'8C'3A, 0x3F'6B'35, 0x78'93'3C};
    const auto green = [&](std::uint32_t next) { return Finish{Material::Cloth, kGreens[(kind + next) % kGreens.size()]}; };
    here.cylinder(Finish::kDarkWood, {0.0F, 1.2F * size, 0.0F}, 0.34F * size, 3.2F * size);
    here.ball(green(0), {0.0F, 3.9F * size, 0.0F}, 2.9F * size);
    here.ball(green(1), {0.9F * size, 3.3F * size, 0.4F * size}, 2.0F * size);
    here.ball(green(0), {-0.8F * size, 3.4F * size, -0.5F * size}, 2.1F * size);
}

void StreetThings::fir(const Carpenter& here, float size) {
    const Finish needles{Material::Cloth, 0x2F'57'3A};
    here.cylinder(Finish::kDarkWood, {0.0F, 0.5F * size, 0.0F}, 0.3F * size, 1.6F * size);
    here.cone(needles, {0.0F, 2.3F * size, 0.0F}, 2.9F * size, 2.6F * size);
    here.cone(needles, {0.0F, 3.7F * size, 0.0F}, 2.2F * size, 2.3F * size);
    here.cone(needles, {0.0F, 5.0F * size, 0.0F}, 1.4F * size, 2.0F * size);
}

void StreetThings::hedge(const Carpenter& here, float length) {
    here.box({Material::Cloth, 0x45'6E'34}, {0.0F, 0.3F, 0.0F}, {length, 1.1F, 0.6F});
}

void StreetThings::flower_bed(const Carpenter& here, std::uint32_t color) {
    here.box(Finish::kPlinth, {0.0F, 0.05F, 0.0F}, {2.4F, 0.5F, 0.9F});
    here.box(Finish::kLeaves, {0.0F, 0.3F, 0.0F}, {2.2F, 0.24F, 0.7F});
    for (const auto x : {-0.75F, 0.0F, 0.75F}) {
        here.cone({Material::Cloth, color}, {x, 0.52F, x * 0.2F}, 0.5F, 0.3F);
    }
}

void StreetThings::stall(const Carpenter& here, std::uint32_t cloth, std::uint32_t goods) {
    for (const auto x : {-1.25F, 1.25F}) {
        here.box(Finish::kDarkWood, {x, 1.15F, 0.7F}, {0.09F, 2.5F, 0.09F});
        here.box(Finish::kDarkWood, {x, 1.3F, -0.7F}, {0.09F, 2.8F, 0.09F});
    }
    here.box({Material::Cloth, cloth}, {0.0F, 2.58F, 0.0F}, {2.9F, 0.06F, 2.1F}, Carpenter::about_x(0.2F));
    here.box(Finish::kLightWood, {0.0F, 0.42F, 0.45F}, {2.4F, 1.0F, 0.7F});
    for (const auto x : {-0.8F, 0.0F, 0.8F}) {
        here.box(Finish::kDarkWood, {x, 0.98F, 0.45F}, {0.7F, 0.14F, 0.55F});
        here.cone({Material::Cloth, goods}, {x, 1.13F, 0.45F}, 0.5F, 0.22F);
    }
}

void StreetThings::parasol_table(const Carpenter& here, std::uint32_t cloth) {
    here.cylinder(Finish::kLightWood, {0.0F, 0.74F, 0.0F}, 0.95F, 0.05F);
    here.box(Finish::kTrim, {0.0F, 1.2F, 0.0F}, {0.06F, 2.5F, 0.06F});
    here.cone({Material::Cloth, cloth}, {0.0F, 2.5F, 0.0F}, 2.6F, 0.55F);
    for (const auto x : {-0.8F, 0.8F}) {
        here.cylinder(Finish::kDarkWood, {x, 0.22F, 0.0F}, 0.38F, 0.5F);
    }
}

void StreetThings::fountain(const Carpenter& here) {
    here.cylinder(Finish::kPlinth, {0.0F, 0.15F, 0.0F}, 6.0F, 0.9F);
    here.cylinder(Finish::kWater, {0.0F, 0.17F, 0.0F}, 5.3F, 0.9F);
    here.cylinder(Finish::kPlinth, {0.0F, 1.1F, 0.0F}, 0.6F, 1.6F);
    here.cylinder(Finish::kPlinth, {0.0F, 1.85F, 0.0F}, 2.2F, 0.22F);
    here.cylinder(Finish::kWater, {0.0F, 1.87F, 0.0F}, 1.9F, 0.22F);
    here.cylinder(Finish::kPlinth, {0.0F, 2.3F, 0.0F}, 0.3F, 0.8F);
    here.ball(Finish::kWater, {0.0F, 2.85F, 0.0F}, 0.5F);
}

void StreetThings::clock_tower(const Carpenter& here) {
    constexpr float kSide = 4.6F;
    constexpr float kLeg = 1.1F;
    constexpr float kArch = 3.4F;
    constexpr float kTop = 14.0F;
    const Finish stone{Material::Stone, 0xD9'C9'A8};
    const Finish roof{Material::Stone, 0x5A'6B'78};
    for (const auto x : {-1.0F, 1.0F}) {
        for (const auto z : {-1.0F, 1.0F}) {
            const auto along = (kSide - kLeg) / 2.0F;
            here.box(stone, {x * along, kArch / 2.0F - 0.3F, z * along}, {kLeg, kArch + 0.6F, kLeg});
            here.box(stone, {x * 1.7F, kTop + 1.3F, z * 1.7F}, {0.45F, 2.6F, 0.45F});
        }
    }
    here.box(stone, {0.0F, (kArch + kTop) / 2.0F, 0.0F}, {kSide, kTop - kArch, kSide});
    for (const auto y : {kArch + 0.1F, 9.0F, kTop}) {
        here.box(Finish::kTrim, {0.0F, y, 0.0F}, {kSide + 0.4F, 0.28F, kSide + 0.4F});
    }
    for (int side = 0; side < 4; ++side) {
        const auto face = here.at({0.0F, 11.5F, 0.0F}, static_cast<float>(side) * kQuarter).at({0.0F, 0.0F, kSide / 2.0F});
        face.cylinder(Finish::kIron, {}, 2.9F, 0.16F, Carpenter::about_x(kQuarter));
        face.cylinder(Finish::kLinen, {}, 2.6F, 0.22F, Carpenter::about_x(kQuarter));
        // Ten past ten.
        face.box(Finish::kIron, {-0.3F, 0.18F, 0.13F}, {0.12F, 0.75F, 0.05F}, Carpenter::about_z(1.05F));
        face.box(Finish::kIron, {0.4F, 0.25F, 0.14F}, {0.09F, 1.0F, 0.05F}, Carpenter::about_z(-1.0F));
        here.at({}, static_cast<float>(side) * kQuarter).box(Finish::kGlass, {0.0F, 6.3F, kSide / 2.0F}, {0.8F, 1.9F, 0.1F});
    }
    here.cone({Material::Metal, 0xC9'9A'3C}, {0.0F, kTop + 1.5F, 0.0F}, 1.3F, 1.3F);
    here.box(roof, {0.0F, kTop + 2.75F, 0.0F}, {kSide + 0.2F, 0.3F, kSide + 0.2F});
    here.cone(roof, {0.0F, kTop + 4.6F, 0.0F}, kSide + 0.1F, 3.4F);
}

void StreetThings::gate(const Carpenter& here) {
    const Finish stone{Material::Stone, 0xD9'C9'A8};
    for (const auto x : {-3.7F, 3.7F}) {
        here.box(stone, {x, 2.3F, 0.0F}, {1.2F, 5.6F, 1.2F});
        here.cone({Material::Stone, 0xA8'4F'36}, {x, 5.9F, 0.0F}, 1.8F, 1.6F);
        here.box(Finish::kLamp, {x, 2.9F, 0.62F}, {0.3F, 0.5F, 0.2F});
    }
    here.box(Finish::kDarkWood, {0.0F, 4.5F, 0.0F}, {6.4F, 0.4F, 0.5F});
    for (const auto x : {-2.2F, 0.0F, 2.2F}) {
        here.box({Material::Cloth, x == 0.0F ? 0xE0'A9'3BU : 0x3F'6E'7AU}, {x, 3.8F, 0.0F}, {0.8F, 1.1F, 0.05F});
    }
}

}  // namespace vw::bot
