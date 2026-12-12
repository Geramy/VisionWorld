#include <VWClient/Options/OptionsDesk.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Options/LandOptions.hpp>
#include <VWClientCore/Options/TargetFinder.hpp>

#include <simd/simd.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <utility>

namespace vw::client {
namespace {

std::size_t row_count(const OptionSheet& sheet) {
    return sheet.shown().size() + (sheet.has_more() ? 1 : 0);
}

OptionPage page_of(const Target& target, const std::string& step, const OptionSheet& sheet,
                   std::uint32_t number) {
    const bool is_person = target.player != PlayerId{};
    std::string title = is_person ? "This person" : "This place";
    if (!step.empty()) {
        title = step;
    } else if (target.land) {
        title = target.land->title();
    } else if (!target.name.empty()) {
        title = target.name;
    }
    OptionPage page{.number = number,
                    .title = std::move(title),
                    .city = target.land && target.land->city ? target.land->city->name : "",
                    .metres_away = target.metres_away,
                    .rows = {}};
    for (const auto& option : sheet.shown()) {
        page.rows.push_back({option.name, option.symbol});
    }
    if (sheet.has_more()) {
        page.rows.push_back({"More", "ellipsis"});
    }
    return page;
}

}  // namespace

OptionsDesk::OptionsDesk(HandReader& hands, OptionsLink& link, LandLink& land)
    : hands_(hands), link_(link), land_(land, link.on_land_outcome) {
    LandOptions::add(link.options, {.claim = link.on_claim, .request = [this](const auto& request) {
                                        land_.request(request);
                                    }});
}

OptionsDesk::Open::Open(Offer offered, const HeadPose& from)
    : offer(std::move(offered)),
      head(from),
      board(offer.look, offer.metres, head, row_count(sheet)) {}

void OptionsDesk::press() {
    if (!open_) {
        return;
    }
    const auto result = press_.update(hands_.claims(), open_->board);
    if (result.chosen) {
        choose(*result.chosen);
    } else if (result.is_beside) {
        close();
    }
}

void OptionsDesk::watch(const std::optional<Pinch>& hand, bool is_walking, const Scene& scene,
                        float seconds) {
    if (is_walking) {
        close();
    }
    hear_of_land(scene);
    const bool is_complete = hold_.update(hand, is_walking, seconds);
    const auto& pinch = hold_.pinch();
    if (pinch && pinch->number != offer_.pinch) {
        offer_ = offer(*pinch, scene);
        ask_about_land(offer_.target);
        is_waiting_ = false;
    }
    is_waiting_ = (is_waiting_ || is_complete) && !is_walking;
    if (is_waiting_ && is_worth_showing(offer_)) {
        hands_.claims().claim(offer_.pinch);
        open(offer_, scene);
    }
}

void OptionsDesk::ask_about_land(const Target& target) {
    const auto has = [&](Ability ability) {
        return std::ranges::find(target.abilities, ability) != target.abilities.end();
    };
    if (has(Ability::Ground) || has(Ability::Map)) {
        land_.ask(target.place);
    } else {
        land_.forget();
    }
}

void OptionsDesk::hear_of_land(const Scene& scene) {
    while (const auto request = link_.land_requests.take()) {
        land_.request(*request);
    }
    land_.take_answers();
    if (open_ && press_.pressed()) {
        // The rows must not move now.
        return;
    }
    auto news = land_.take_news();
    if (!news || (open_ && !open_->offer.step.empty())) {
        return;
    }
    auto& offer = open_ ? open_->offer : offer_;
    offer.target.land = std::move(news);
    offer.options = link_.options.for_target(offer.target);
    if (open_) {
        open(Offer{offer}, scene);
    }
}

void OptionsDesk::show(const HeldPlace& held, const Scene& scene) {
    // A little nearer than the map, so that it is in front of it.
    constexpr float kNearer = 0.9F;
    const simd_float3 eyes{scene.head.x, scene.head.y, scene.head.z};
    const auto vector = [](const wire::Vec3& v) { return simd_float3{v.x(), v.y(), v.z()}; };
    const auto to_spot = vector(held.map.centre) + vector(held.map.right) * held.spot.right +
                         vector(held.map.up) * held.spot.up - eyes;
    const auto way = simd_normalize(to_spot);
    const auto from_here = offset_between(scene.here, held.place);
    Target target{.abilities = {Ability::Map},
                  .place = held.place,
                  .metres_away = std::hypot(from_here.x(), from_here.z()),
                  .is_on_large_map = held.is_on_large_map,
                  .is_marked = held.is_on_mark};
    ask_about_land(target);
    auto options = link_.options.for_target(target);
    if (!options.empty()) {
        open({.look = {{eyes.x, eyes.y, eyes.z}, {way.x, way.y, way.z}},
              .metres = simd_length(to_spot) * kNearer,
              .target = std::move(target),
              .options = std::move(options)},
             scene);
    }
}

void OptionsDesk::open(Offer offer, const Scene& scene) {
    is_waiting_ = false;
    press_.begin(hands_.claims());
    open_.emplace(std::move(offer), scene.head);
    if (const auto& land = open_->offer.target.land) {
        open_->borders = LandBorders::around(*land, scene.ground, scene.origin);
    }
    show_page();
}

OptionsDesk::Offer OptionsDesk::offer(const Pinch& pinch, const Scene& scene) const {
    if (!pinch.ray) {
        return {.pinch = pinch.number};
    }
    const Sightline look{*pinch.ray, scene.room};
    auto target = TargetFinder{scene.ground}.find(look, scene.people, scene.origin);
    auto options = link_.options.for_target(target);
    const auto metres = target.metres_away;
    return {.pinch = pinch.number,
            .look = *pinch.ray,
            .metres = metres,
            .target = std::move(target),
            .options = std::move(options),
            .step = {}};
}

void OptionsDesk::show_page() {
    open_->number = ++pages_;
    link_.on_page(page_of(open_->offer.target, open_->offer.step, open_->sheet, pages_));
    StartupLog::write(std::format("Options for a thing {:.1f} m away", open_->offer.target.metres_away));
}

void OptionsDesk::choose(std::size_t row) {
    auto& sheet = open_->sheet;
    if (row >= sheet.shown().size()) {
        sheet.show_more();
        open_->board = {open_->offer.look, open_->offer.metres, open_->head, row_count(sheet)};
        show_page();
        return;
    }
    const auto option = sheet.shown()[row];
    StartupLog::write(std::format("The player chose: {}", option.name));
    if (option.steps) {
        show_steps(option);
        return;
    }
    const auto target = open_->offer.target;
    close();
    option.act(target);
}

void OptionsDesk::show_steps(const Option& option) {
    auto offer = open_->offer;
    offer.options = option.steps(offer.target);
    offer.step = option.name;
    auto borders = open_->borders;
    open_.emplace(std::move(offer), open_->head);
    open_->borders = std::move(borders);
    show_page();
}

std::optional<OptionsMoment> OptionsDesk::moment() const {
    return open_ ? std::optional{OptionsMoment{open_->board, open_->number, press_.pressed(),
                                               open_->borders}}
                 : std::nullopt;
}

HoldRing OptionsDesk::ring() const {
    if (open_) {
        // Stays around what the options are for.
        return {1.0F, open_->offer.look, true};
    }
    return !is_worth_showing(offer_) ? HoldRing{} : HoldRing{hold_.progress(), offer_.look, true};
}

}  // namespace vw::client
