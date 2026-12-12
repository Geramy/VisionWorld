#include <VWClient/Options/OptionsHelper.hpp>

#include <VWClientCore/Options/PeopleOptions.hpp>
#include <VWClientCore/Options/TravelOptions.hpp>
#include <VWClientCore/Ownership/LandWords.hpp>
#include <VWClientCore/Ownership/RequestWords.hpp>
#include <VWClientCore/World/TravelWords.hpp>

#import <Foundation/Foundation.h>

#include <utility>

namespace vw::client {

std::shared_ptr<OptionsHelper> OptionsHelper::make(std::shared_ptr<TravelLink> travels,
                                                   std::shared_ptr<FriendsLink> friends,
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
    PeopleOptions::add(made->link_.options, made->deeds_);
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
    link_.on_claim = [weak, ask = views_.ask_for_name](const land::CityPlace& city) {
        if (const auto self = weak.lock()) {
            const std::scoped_lock lock{self->mutex_};
            self->wanted_ = city;
        }
        dispatch_async(dispatch_get_main_queue(), ^{
          ask();
        });
    };
    link_.on_land_outcome = [weak](const auto& request, const auto& refusal) {
        if (const auto self = weak.lock()) {
            const std::scoped_lock lock{self->mutex_};
            self->notice_ = what_became_of(request, refusal);
        }
    };
}

void OptionsHelper::claim(std::string name) {
    const std::scoped_lock lock{mutex_};
    if (!link_.land_requests.post(land::ClaimCity{.place = wanted_, .name = std::move(name)})) {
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
    const std::scoped_lock lock{mutex_};
    return std::exchange(notice_, {});
}

}  // namespace vw::client
