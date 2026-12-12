#include <VWClientCore/Look/Wardrobe.hpp>

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Look/Palette.hpp>
#include <VWClientCore/Look/PersonColors.hpp>

#include <algorithm>
#include <array>
#include <span>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::LookSlot;

constexpr std::array kFromTopToBottom{LookSlot::Hat,    LookSlot::Outerwear, LookSlot::Outfit, LookSlot::Top,
                                      LookSlot::Bottom, LookSlot::Socks,     LookSlot::Shoes};

Wardrobe::Colors choice(const AvatarLook& look, LookSlot slot, std::vector<std::uint32_t> own,
                        std::span<const std::uint32_t> all) {
    const auto tint = look.item(slot).tint;
    const auto chosen = tint == AvatarLook::kAsMade ? own.front() : tint;
    for (const auto color : all) {
        if (std::ranges::find(own, color) == own.end()) {
            own.push_back(color);
        }
    }
    return {slot, std::move(own), chosen};
}

}  // namespace

const PersonNote* Wardrobe::note_of(const AvatarLook& look) const {
    const auto person = std::ranges::find(*people_, look.person(), &PersonNote::name);
    return person == people_->end() ? nullptr : &*person;
}

std::vector<SliderGroup> Wardrobe::sliders(const AvatarLook& look) const {
    const auto* person = note_of(look);
    return person == nullptr ? std::vector<SliderGroup>{} : SliderGroup::of(person->sliders);
}

std::vector<Wardrobe::Colors> Wardrobe::colors(const AvatarLook& look) const {
    const auto* person = note_of(look);
    if (person == nullptr) {
        return {};
    }
    std::vector<Colors> found{choice(look, LookSlot::Skin, {person->skin}, Palette::kSkin)};
    if (person->hair) {
        found.push_back(choice(look, LookSlot::Hair, {*person->hair}, Palette::kHair));
    }
    if (person->eyes) {
        const auto skin = look.item(LookSlot::Skin).tint;
        const auto eyes = skin == AvatarLook::kAsMade ? *person->eyes : PersonColors::eyes_for(*person->eyes, skin);
        found.push_back(choice(look, LookSlot::Eyes, {eyes}, Palette::kEyes));
    }
    for (const auto slot : kFromTopToBottom) {
        const auto piece = std::ranges::find(person->pieces, slot, &PersonNote::Piece::slot);
        if (piece != person->pieces.end()) {
            found.push_back(choice(look, slot, piece->colors, Palette::kClothes));
        }
    }
    return found;
}

AvatarLook Wardrobe::with_person(const AvatarLook& look, std::string_view name) {
    AvatarLook next;
    next.set_person(name);
    next.wear(LookSlot::Skin, look.item(LookSlot::Skin));
    next.wear(LookSlot::Hair, look.item(LookSlot::Hair));
    next.wear(LookSlot::Eyes, look.item(LookSlot::Eyes));
    return next;
}

AvatarLook Wardrobe::with_color(AvatarLook look, LookSlot slot, std::uint32_t color) {
    auto item = look.item(slot);
    // White itself means that nothing was chosen, and nobody sees this difference.
    item.tint = color == AvatarLook::kAsMade ? 0xFE'FE'FE : color;
    look.wear(slot, item);
    return look;
}

AvatarLook Wardrobe::surprise(std::uint64_t dice) const {
    const auto roll = [&](std::uint32_t number, std::size_t sides) { return body::trait_bits(dice, number) % sides; };
    const auto& person = (*people_)[roll(0, people_->size())];
    AvatarLook look;
    look.set_person(person.name);
    std::uint32_t number = 1;
    for (const auto& piece : person.pieces) {
        look = with_color(std::move(look), piece.slot, piece.colors[roll(number++, piece.colors.size())]);
    }
    return look;
}

}  // namespace vw::client
