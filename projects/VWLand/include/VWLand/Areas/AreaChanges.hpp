#pragma once

#include <VWLand/Areas/City.hpp>
#include <VWLand/Areas/LandArea.hpp>
#include <VWLand/Core/Changes.hpp>

namespace vw::land {

struct AreaChanges {
    Changes<City> cities;
    Changes<LandArea> areas;
};

}  // namespace vw::land
