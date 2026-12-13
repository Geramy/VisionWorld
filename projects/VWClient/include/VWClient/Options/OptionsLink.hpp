#pragma once

#include <VWClient/Sign/SignPicture.hpp>
#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Options/OptionPage.hpp>
#include <VWClientCore/Ownership/LandDesk.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace vw::client {

struct OptionPicture {
    /// That of the page.
    std::uint32_t number = 0;
    std::shared_ptr<const SignPicture> picture;
};

/// What the world, on the drawing thread, and the app, on the main thread, tell each other
/// about the options of a thing. Set all functions before the world opens.
struct OptionsLink {
    /// Used on the drawing thread. What belongs to the app goes to the main thread itself.
    OptionList options;
    /// Asks for a picture of the page. Called on the drawing thread.
    std::function<void(const OptionPage&)> on_page = [](const OptionPage&) {};
    LatestValue<OptionPicture> pictures;
    /// Asks for a name for the new city, on the drawing thread.
    std::function<void(const land::CityPlace&)> on_claim = [](const land::CityPlace&) {};
    /// What the app wants to do with land.
    Mailbox<land::LandRequest> land_requests;
    /// What became of that, on the drawing thread.
    LandDesk::Tell on_land_news = [](const std::string&) {};
};

}  // namespace vw::client
