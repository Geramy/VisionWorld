#pragma once

#include <VWClient/Sign/SignPicture.hpp>
#include <VWClientCore/Options/GiveOption.hpp>
#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Options/OptionPage.hpp>
#include <VWClientCore/Ownership/LandDesk.hpp>
#include <VWClientCore/Ownership/RightsLink.hpp>
#include <VWClientCore/Things/BuildWish.hpp>
#include <VWClientCore/Things/ObjectEditLink.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <variant>
#include <vector>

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
    struct LemonWorld {
        std::uint64_t request = 0;
        PersonId selected_owner{}, land_owner{};
        std::string owner_name;
        std::string location, surroundings, selected, land, land_without_owner, players, places, nearby_places, matched_place, nearest_object;
    };
    struct LemonQuestion { std::uint64_t request = 0; bool land = false; std::string place; };
    LatestValue<LemonQuestion> lemon_world_requests;
    LatestValue<LemonWorld> lemon_world;
    /// Asks for a picture of the page. Called on the drawing thread.
    std::function<void(const OptionPage&)> on_page = [](const OptionPage&) {};
    LatestValue<OptionPicture> pictures;
    /// Asks for the name that the request lacks, on the drawing thread.
    std::function<void(const land::LandRequest&)> on_name_missing = [](const land::LandRequest&) {};
    /// Who may get land from the player, on the drawing thread.
    GiveOption::Heirs heirs = [] { return std::vector<Heir>{}; };
    /// What the player wants to change about who may do what on land. Set before the world opens.
    std::shared_ptr<RightsLink> rights;
    /// Opens the page about that, on the drawing thread.
    std::function<void()> on_rights_page = [] {};
    /// Opens the in-world Luau script editor page for a thing, on the drawing thread.
    std::function<void(ThingId)> on_script_page = [](ThingId) {};
    /// Opens the full Object Edit Mode inspector page for a thing, on the drawing thread.
    std::function<void(ThingId)> on_edit_page = [](ThingId) {};
    /// Shared bridge for Object Edit Mode state & commands.
    std::shared_ptr<ObjectEditLink> object_edit = std::make_shared<ObjectEditLink>();
    /// What the app wants to do with land.
    Mailbox<land::LandRequest> land_requests;
    /// What it wants to have built.
    Mailbox<BuildWish> to_build;
    /// One for each change of a thing that it wants to take back.
    Mailbox<std::monostate> steps_back;
    /// What became of that, on the drawing thread.
    LandDesk::Tell on_land_news = [](const std::string&) {};
};

}  // namespace vw::client
