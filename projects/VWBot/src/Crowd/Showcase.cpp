#include <VWBot/Crowd/Showcase.hpp>

#include <VWClientCore/Land/LandAhead.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>
#include <VWClientCore/Look/Wardrobe.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <array>
#include <cmath>
#include <numbers>
#include <string_view>

namespace vw::bot {
namespace {

/// See tools/avatar/people/cast.json.
constexpr std::array<std::string_view, Showcase::kPeople> kNames{"ada", "ben",   "chen", "dora",
                                                                 "emi", "farid", "gita", "hugo"};
static_assert(client::kClothesSets.size() + 1 == Showcase::kSets);

/// From the first to the last of a row, as seen from the middle.
constexpr float kArc = 150.0F * std::numbers::pi_v<float> / 180.0F;
/// Which way the middle of the rows lies: 0 is east, and it grows towards south.
constexpr float kMiddleOfArc = 0.0F;
constexpr float kFarFromStartMetres = 100.0F;

}  // namespace

wire::Vec3 Showcase::spot(std::uint32_t number) {
    // The back row goes first, or the front row would be in its way.
    const auto row = number < kPeople ? 1.0F : 0.0F;
    // Whoever is behind looks through between two in front.
    const auto seat = (static_cast<float>(number % kPeople) + 0.5F * row) / (kPeople - 0.5F);
    const auto angle = kMiddleOfArc + kArc * (seat - 0.5F);
    const auto metres = kFrontMetres + kRowMetres * row;
    return {metres * std::cos(angle), 0.0F, metres * std::sin(angle)};
}

float Showcase::yaw(std::uint32_t number) {
    const auto place = spot(number);
    return std::atan2(place.x(), place.z());
}

std::optional<avatar::AvatarLook> Showcase::look(std::uint32_t number) {
    if (number >= kBots) {
        return std::nullopt;
    }
    avatar::AvatarLook look;
    look.set_person(kNames.at(number % kPeople));
    const auto set = number / kPeople;
    return set == 0 ? look : client::Wardrobe::with_clothes(look, client::kClothesSets.at(set - 1).number);
}

std::string Showcase::name(const avatar::AvatarLook& look) {
    const auto* clothes = client::ClothesSet::worn_in(look);
    return clothes == nullptr ? look.person() : clothes->file_name(look.person());
}

wire::WorldPosition Showcase::middle(const wire::WorldPosition& arrived) {
    static const auto start = client::LandAhead::start();
    const auto way = offset_between(start, arrived);
    return std::hypot(way.x(), way.z()) < kFarFromStartMetres ? start : arrived;
}

}  // namespace vw::bot
