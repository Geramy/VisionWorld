#pragma once

#include <VWBot/Town/Carpenter.hpp>
#include <VWBot/Town/HousePlan.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::bot {

/// What stands in a house. Around the door, the stairs and between the things there is room to
/// walk for somebody who is 50 cm wide.
class HouseRooms {
public:
    /// Where HouseShell was built.
    static void furnish(const Carpenter& here, const HousePlan& plan);
    /// Along the back of a house without stairs.
    static void add_shelf(const Carpenter& here, const HousePlan& plan);
    static constexpr std::size_t kShelfThings = 3;

private:
    static void add_home(const Carpenter& here, const HousePlan& plan);
    static void add_shop(const Carpenter& here, const HousePlan& plan);
    static void add_cafe(const Carpenter& here, const HousePlan& plan);
    static void add_bed(const Carpenter& here, std::uint32_t blanket);
    static void add_table(const Carpenter& here, int stools);
};

}  // namespace vw::bot
