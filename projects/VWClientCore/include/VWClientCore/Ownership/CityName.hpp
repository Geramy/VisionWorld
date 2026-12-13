#pragma once

#include <VWShared/Land/LandRequest.hpp>

#include <string>
#include <string_view>

namespace vw::client {

/// Some requests need the name of a city. The player types it on a page of the menu.
class CityName {
public:
    /// The page that asks for it.
    [[nodiscard]] static std::string_view page_for(const land::LandRequest& request);
    [[nodiscard]] static land::LandRequest put_in(land::LandRequest request, std::string name);
};

}  // namespace vw::client
