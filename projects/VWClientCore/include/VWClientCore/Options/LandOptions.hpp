#pragma once

#include <VWClientCore/Options/OptionList.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <functional>

namespace vw::client {

/// What the player may do with the land they look at, as the server says. Nothing is shown
/// before it has.
class LandOptions {
public:
    struct Actions {
        /// Asks for the name of the new city first.
        std::function<void(const land::CityPlace&)> claim;
        std::function<void(const land::LandRequest&)> request;
    };

    static void add(OptionList& options, const Actions& actions);
};

}  // namespace vw::client
