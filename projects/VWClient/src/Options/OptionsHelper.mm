#include <VWClient/Options/OptionsHelper.hpp>

#include <VWClientCore/Options/PeopleOptions.hpp>
#include <VWClientCore/Options/ThingOwnerOptions.hpp>
#include <VWClientCore/Options/TravelOptions.hpp>
#include <VWClientCore/Ownership/CityName.hpp>
#include <VWClientCore/Ownership/LandWords.hpp>
#include <VWClientCore/World/TravelWords.hpp>

#import <Foundation/Foundation.h>

#include <utility>

namespace vw::client {

std::shared_ptr<OptionsHelper> OptionsHelper::make(std::shared_ptr<TravelLink> travels,
                                                   std::shared_ptr<FriendsLink> friends,
                                                   const std::shared_ptr<ChatLink>& chat,
                                                   std::shared_ptr<RightsLink> rights,
                                                   Views views) {
    std::shared_ptr<OptionsHelper> made{
        new OptionsHelper{std::move(travels), std::move(friends), std::move(views)}};
    const auto show = made->views_.show_options;
    made->link_.on_page = [show](const OptionPage& page) {
        // A block would keep a mere reference to the page.
        const auto copy = page;
        dispatch_async(dispatch_get_main_queue(), ^{
          show(copy);
        });
    };
    made->add_travelling();
    PeopleOptions::add(made->link_.options, made->deeds_,
                       {.write = [chat](PersonId person) { chat->turn_to(person); },
                        .report = [chat](PersonId person, const std::string& name) {
                            chat->begin_report({.person = person, .name = name});
                        }});
    ThingOwnerOptions::add(made->link_.options, made->deeds_, [chat](const Target& target) {
        chat->begin_report({target.owner, target.owner_name, target.thing});
    });
    made->link_.rights = std::move(rights);
    made->add_land();
    return made;
}

void OptionsHelper::add_travelling() {
    TravelOptions::add(link_.options, [travels = travels_](const Target& target) {
        const auto destination = target.player != PlayerId{}
                                     ? TravelLink::Destination{target.player}
                                     : TravelLink::Destination{target.place};
        dispatch_async(dispatch_get_main_queue(), ^{
          travels->travel_to(destination);
        });
    });
}

void OptionsHelper::add_land() {
    // The link is part of this, and must not keep it alive.
    const std::weak_ptr<OptionsHelper> weak = weak_from_this();
    link_.on_name_missing = [weak, open = views_.open_page](const land::LandRequest& request) {
        if (const auto self = weak.lock()) {
            const std::scoped_lock lock{self->mutex_};
            self->wanted_ = request;
        }
        const std::string page{CityName::page_for(request)};
        dispatch_async(dispatch_get_main_queue(), ^{
          open(page);
        });
    };
    link_.on_rights_page = [open = views_.open_page] {
        dispatch_async(dispatch_get_main_queue(), ^{
          open("rights");
        });
    };
    link_.on_script_page = [open = views_.open_page](ThingId) {
        dispatch_async(dispatch_get_main_queue(), ^{
          open("script");
        });
    };
    link_.on_edit_page = [open = views_.open_page](ThingId) {
        dispatch_async(dispatch_get_main_queue(), ^{
          open("edit");
        });
    };
    link_.heirs = [deeds = deeds_] { return Heir::of(*deeds->view()); };
    link_.on_land_news = [weak](std::string words) {
        if (const auto self = weak.lock()) {
            const std::scoped_lock lock{self->mutex_};
            self->notice_ = std::move(words);
        }
    };
}

void OptionsHelper::give_name(std::string name) {
    const std::scoped_lock lock{mutex_};
    if (!link_.land_requests.post(CityName::put_in(wanted_, std::move(name)))) {
        notice_ = in_words(land::Refusal::Busy);
    }
}

std::string OptionsHelper::take_notice() {
    if (const auto answer = travels_->take_answer()) {
        return std::string{why_not(*answer)};
    }
    if (auto words = deeds_->take_notice(); !words.empty()) {
        return words;
    }
    if (auto words = link_.rights->take_notice(); !words.empty()) {
        return words;
    }
    const std::scoped_lock lock{mutex_};
    return std::exchange(notice_, {});
}

}  // namespace vw::client
