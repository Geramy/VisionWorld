#pragma once

#include <VWBot/Town/Carpenter.hpp>

#include <cstdint>

namespace vw::bot {

/// What stands along streets and in gardens. The spot of the carpenter is on the ground.
struct StreetThings {
    static void lantern(const Carpenter& here);
    /// Whoever sits on it looks to +z.
    static void bench(const Carpenter& here);
    /// `size` is about 1, and `kind` one of four greens.
    static void leafy_tree(const Carpenter& here, float size, std::uint32_t kind);
    static void fir(const Carpenter& here, float size);
    static void hedge(const Carpenter& here, float length);
    static void flower_bed(const Carpenter& here, std::uint32_t color);
    /// Its counter looks to +z.
    static void stall(const Carpenter& here, std::uint32_t cloth, std::uint32_t goods);
    static void parasol_table(const Carpenter& here, std::uint32_t cloth);
    static void fountain(const Carpenter& here);
    /// Four legs to walk through below, a clock on each side, and a roof 19 m up.
    static void clock_tower(const Carpenter& here);
    /// Over a street that leads along z and is 6 m wide.
    static void gate(const Carpenter& here);
};

}  // namespace vw::bot
