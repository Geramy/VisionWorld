#pragma once

#include <VWClientCore/Options/GiveOption.hpp>
#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Ownership/RightsLink.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <functional>
#include <memory>

namespace vw::client {

/// What the player may do with the land they look at, as the server says. Nothing is shown
/// before it has.
class LandOptions {
public:
    struct Actions {
        /// Asks for the name that is missing first.
        std::function<void(const land::LandRequest&)> ask_for_name;
        std::function<void(const land::LandRequest&)> request;
        /// Who may get the player's land.
        GiveOption::Heirs heirs;
        std::shared_ptr<RightsLink> rights;
        /// Opens the page about the land that `rights` looks at.
        std::function<void()> open_rights;
    };

    static void add(OptionList& options, const Actions& actions);
};

}  // namespace vw::client
