#pragma once

#include <VWBot/Town/Carpenter.hpp>
#include <VWBot/Town/HousePlan.hpp>

namespace vw::bot {

/// Walls, floors, windows and the roof of a house that one can walk into. The spot of the
/// carpenter is the middle of the ground floor, and the front looks to +z.
class HouseShell {
public:
    /// The foundation reaches `foundation` metres down, so that no gap shows on a slope.
    static void build(const Carpenter& here, const HousePlan& plan, float foundation);

    static constexpr float kDoorWide = 1.3F;
    static constexpr float kDoorHigh = 2.2F;

private:
    static void build_front(const Carpenter& here, const HousePlan& plan);
    static void build_windows(const Carpenter& here, const HousePlan& plan);
    static void build_upper_floor(const Carpenter& here, const HousePlan& plan);
    static void build_roof(const Carpenter& here, const HousePlan& plan);
};

}  // namespace vw::bot
