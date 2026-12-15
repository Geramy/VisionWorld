#include <VWClient/Options/OptionsDesk.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Options/LandOptions.hpp>
#include <VWClientCore/Ownership/LandWords.hpp>

#include <algorithm>
#include <format>
#include <string>
#include <utility>

namespace vw::client {
namespace {

bool has(const Target& target, Ability ability) {
    return std::ranges::find(target.abilities, ability) != target.abilities.end();
}

}  // namespace

OptionsDesk::OptionsDesk(HandReader& hands, OptionsLink& link, LandLink& land)
    : hands_(hands), link_(link), land_(land, [this](auto words) { tell(std::move(words)); }) {
    LandOptions::add(link.options,
                     {.ask_for_name = link.on_name_missing,
                      .request = [this](const auto& request) { land_.request(request); },
                      .heirs = link.heirs,
                      .rights = link.rights,
                      .open_rights = link.on_rights_page});
}

OptionsDesk::Open::Open(Offer offered, const Surroundings& around)
    : offer(std::move(offered)), board(place.hang(thing(), shown(), around.head, around.hung, around.fit)) {
    board.move_by(around.moved);
    if (offer.target.player != PlayerId{}) {
        person.emplace(offer.target.player, offer.look, offer.metres);
    } else if (has(offer.target, Ability::Ground)) {
        spot.emplace(offer.target.place, around.here, offer.look);
    }
}

BoardPlace::Thing OptionsDesk::Open::thing() const {
    const bool is_person = offer.target.player != PlayerId{};
    return {.look = offer.look,
            .metres_away = offer.metres,
            .half_width = is_person ? FollowedPerson::kHalfWidthMetres : 0.0F};
}

void OptionsDesk::press() {
    if (!open_) { return; }
    const auto result = press_.update(hands_.claims(), open_->board);
    if (result.dragged) {
        open_->board.move_by(*result.dragged);
        moved_offset_ = {moved_offset_.x() + result.dragged->x(),
                         moved_offset_.y() + result.dragged->y(),
                         moved_offset_.z() + result.dragged->z()};
        around_.moved = moved_offset_;
    } else if (result.chosen) {
        choose(*result.chosen);
    } else if (result.is_beside) {
        close();
    }
}

void OptionsDesk::pause() {
    close();
    is_waiting_ = false;
    static_cast<void>(hold_.update(clicking_pinch(), true, 0.0F));
}

const std::optional<Pinch>& OptionsDesk::clicking_pinch() {
    clicking_ = hands_.claims().unclaimed().clicking();
    return clicking_.other ? clicking_.other : clicking_.walking;
}

void OptionsDesk::watch(std::optional<std::uint32_t> walking_pinch, const Scene& scene,
                        float seconds) {
    look_around(scene);
    follow(scene, seconds);
    hear_of_land(scene, seconds);
    light(scene);
    const auto& hand = clicking_pinch();
    const bool is_walking = hand && hand->number == walking_pinch;
    const bool is_complete = hold_.update(hand, is_walking, seconds);
    const auto& pinch = hold_.pinch();
    if (pinch && pinch->number != offer_.pinch) {
        offer_ = Offer::of(*pinch, scene, link_.options);
        ask_about_land(offer_.target);
        is_waiting_ = false;
    }
    is_waiting_ = (is_waiting_ || is_complete) && offer_.pinch != walking_pinch;
    if (is_waiting_ && offer_.is_worth_showing()) {
        hands_.claims().claim(offer_.pinch, "the thing whose options it opens");
        open(offer_, scene);
    }
}

void OptionsDesk::look_around(const Scene& scene) {
    around_ = {.head = scene.head, .here = scene.here, .hung = {}, .fit = scene.fit, .moved = moved_offset_};
    const auto add = [&](const std::optional<RoundTarget>& thing) { if (thing) { around_.hung.add(*thing); } };
    add(scene.small_map);
    std::ranges::for_each(scene.buttons, add);
}

void OptionsDesk::follow(const Scene& scene, float seconds) {
    if (!open_) { return; }
    if (open_->spot && !open_->spot->update(scene.room, scene.head, scene.here, scene.scene)) { close(); return; }
    if (!open_->person) { return; }
    auto& person = *open_->person;
    if (!person.update(scene.people, scene.room, scene.head, seconds)) { close(); return; }
    open_->offer.look = person.look();
    open_->offer.metres = person.metres_away();
    open_->hang(around_);
}

void OptionsDesk::ask_about_land(const Target& target) {
    if (!target.abilities.empty() && target.player == PlayerId{} && !has(target, Ability::Waypoint)) {
        land_.ask(target.place);
    } else {
        land_.forget();
    }
}

void OptionsDesk::hear_of_land(const Scene& scene, float seconds) {
    while (const auto request = link_.land_requests.take()) {
        land_.request(*request);
    }
    land_.take_answers(seconds);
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

void OptionsDesk::tell(std::string words) const {
    const bool is_on_the_board = open_ && !open_->offer.note.empty() &&
                                 words == in_words(land::Refusal::AskedOnce);
    if (!is_on_the_board) {
        link_.on_land_news(std::move(words));
    }
}

void OptionsDesk::show(Offer offer, const Scene& scene) {
    look_around(scene);
    ask_about_land(offer.target);
    if (!offer.options.empty()) {
        open(std::move(offer), scene);
    }
}

void OptionsDesk::open(Offer offer, const Scene& scene) {
    is_waiting_ = false;
    press_.begin(hands_.claims());
    open_.emplace(std::move(offer), around_);
    selected_.reset();
    show_page();
    light(scene);
}

void OptionsDesk::light(const Scene& scene) {
    if (!open_ || !open_->offer.target.land) {
        return;
    }
    const std::pair wanted{open_->number, selected_row()};
    if (open_->lit != wanted) {
        open_->lit = wanted;
        open_->borders = LandBorders::around(*open_->offer.target.land,
                                             open_->sheet.pieces(wanted.second), scene.ground,
                                             scene.scene);
    }
}

void OptionsDesk::show_page() {
    open_->number = ++pages_;
    auto page = page_of(open_->offer.target, open_->offer.step, open_->sheet, pages_);
    page.note = open_->offer.note;
    link_.on_page(page);
    StartupLog::write(std::format("Options for a thing {:.1f} m away", open_->offer.target.metres_away));
}

void OptionsDesk::choose(std::size_t row) {
    auto& sheet = open_->sheet;
    if (row >= sheet.shown().size()) {
        sheet.show_more();
        open_->hang(around_);
        show_page();
        return;
    }
    const auto option = sheet.shown()[row];
    if (!option.is_possible(open_->offer.target)) {
        close();
        return;
    }
    StartupLog::write(std::format("The player chose: {}", option.name));
    if (option.steps) {
        if (option.act) {
            option.act(open_->offer.target);
        }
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
    offer.note = option.note;
    auto borders = open_->borders;
    open_.emplace(std::move(offer), around_);
    open_->borders = std::move(borders);
    show_page();
}

std::optional<OptionsMoment> OptionsDesk::moment() const {
    return open_ ? std::optional{OptionsMoment{open_->board, open_->number, selected_row(),
                                               open_->borders}}
                 : std::nullopt;
}

HoldRing OptionsDesk::ring() const {
    if (open_) {
        // Stays around what the options are for.
        return {1.0F, open_->spot ? open_->spot->look() : open_->offer.look, true};
    }
    return !offer_.is_worth_showing() ? HoldRing{} : HoldRing{hold_.progress(), offer_.look, true};
}

}  // namespace vw::client
