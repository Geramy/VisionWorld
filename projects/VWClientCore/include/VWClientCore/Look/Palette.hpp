#pragma once

#include <array>
#include <cstdint>

namespace vw::client {

/// Colors that anybody can choose, as seen on a screen.
struct Palette {
    static constexpr std::array<std::uint32_t, 12> kSkin{
        0xEC'CB'B6, 0xE2'B8'9C, 0xD6'A4'82, 0xC8'91'6C, 0xB6'7E'58, 0xA0'6B'48,
        0x8A'5A'3B, 0x74'4A'30, 0x60'3C'27, 0x4C'2F'20, 0x3A'24'19, 0x2B'1B'14};
    static constexpr std::array<std::uint32_t, 16> kHair{
        0x12'0F'0E, 0x2A'1D'17, 0x43'2D'20, 0x62'44'2F, 0x86'66'43, 0xB3'90'5E, 0xD3'BB'8C, 0xE6'DC'C6,
        0x8C'8A'87, 0xC9'C7'C3, 0x57'27'1A, 0x8E'3D'1E, 0xB8'5A'7E, 0x6B'3F'86, 0x2F'56'8E, 0x2E'7A'66};
    static constexpr std::array<std::uint32_t, 12> kClothes{
        0xE8'E6'E1, 0x9A'9A'98, 0x4A'4B'4D, 0x1C'1D'1F, 0x24'34'57, 0x3F'6E'9E,
        0x2E'5E'42, 0x7D'8A'4A, 0xC9'9A'3A, 0xB5'5A'2E, 0x9A'2E'33, 0x6E'3A'62};
};

}  // namespace vw::client
