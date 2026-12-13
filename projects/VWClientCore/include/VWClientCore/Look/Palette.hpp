#pragma once

#include <array>
#include <cstdint>

namespace vw::client {

/// Colors that anybody can choose, as seen on a screen. Those of the skin are between what
/// real people have: anything lighter would be white in the sun.
struct Palette {
    static constexpr std::array<std::uint32_t, 12> kSkin{
        0xD9'B1'9D, 0xCF'A1'89, 0xC5'91'76, 0xB8'81'66, 0xA8'72'57, 0x96'62'48,
        0x83'53'3B, 0x6F'44'30, 0x5B'37'27, 0x48'2C'20, 0x38'23'1A, 0x2A'1B'14};
    static constexpr std::array<std::uint32_t, 16> kHair{
        0x12'0F'0E, 0x2A'1D'17, 0x43'2D'20, 0x62'44'2F, 0x86'66'43, 0xB3'90'5E, 0xD3'BB'8C, 0xE6'DC'C6,
        0x8C'8A'87, 0xC9'C7'C3, 0x5A'30'22, 0x8F'54'33, 0xB8'5A'7E, 0x6B'3F'86, 0x2F'56'8E, 0x2E'7A'66};
    static constexpr std::array<std::uint32_t, 10> kEyes{
        0x2E'1A'0F, 0x4A'2C'17, 0x6E'4B'26, 0x8F'66'2C, 0x5E'66'3C, 0x6F'82'6C, 0x8A'92'96, 0x86'A6'B8,
        0x44'74'98, 0x2B'4C'70};
    static constexpr std::array<std::uint32_t, 12> kClothes{
        0xE8'E6'E1, 0x9A'9A'98, 0x4A'4B'4D, 0x1C'1D'1F, 0x24'34'57, 0x3F'6E'9E,
        0x2E'5E'42, 0x7D'8A'4A, 0xC9'9A'3A, 0xB5'5A'2E, 0x9A'2E'33, 0x6E'3A'62};
};

}  // namespace vw::client
