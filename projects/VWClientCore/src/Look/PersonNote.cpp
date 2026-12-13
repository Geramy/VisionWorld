#include <VWClientCore/Look/PersonNote.hpp>

#include <VWClientCore/Look/ClothesSet.hpp>
#include <VWClientCore/Look/Tone.hpp>

#include <algorithm>

namespace vw::client {
namespace {

std::uint32_t seen(const avatar::Vector3& average, const avatar::Vector3& dye) {
    return Tone::to_color({average.x * dye.x, average.y * dye.y, average.z * dye.z});
}

}  // namespace

PersonNote PersonNote::of(std::string name, const PersonColors& colors) {
    PersonNote note;
    note.name = std::move(name);
    note.skin = Tone::to_color(colors.average(PersonColors::kSkin).value_or(avatar::Vector3{}));
    if (const auto& hair = colors.average(PersonColors::kHair)) {
        note.hair = Tone::to_color(*hair);
    }
    if (const auto& eyes = colors.average(PersonColors::kEyes)) {
        note.eyes = Tone::to_color(*eyes);
    }
    for (std::size_t i = 0; i < colors.pieces().size(); ++i) {
        const auto& piece = colors.pieces()[i];
        const auto& average = colors.average(i + 1);
        if (!average) {
            continue;
        }
        Piece worn{colors.slots()[i], {}};
        for (std::uint32_t dye = 0; dye < piece.dye_count; ++dye) {
            worn.colors.push_back(seen(*average, piece.dyes[dye]));
        }
        note.pieces.push_back(std::move(worn));
    }
    return note;
}

const PersonNote* PersonNote::named(std::string_view name, std::span<const PersonNote> all) {
    const auto note = std::ranges::find(all, name, &PersonNote::name);
    return note == all.end() ? nullptr : &*note;
}

const PersonNote* PersonNote::worn_in(const avatar::AvatarLook& look, std::span<const PersonNote> all) {
    const auto* set = ClothesSet::worn_in(look);
    const auto* dressed = set == nullptr ? nullptr : named(set->file_name(look.person()), all);
    return dressed == nullptr ? named(look.person(), all) : dressed;
}

}  // namespace vw::client
