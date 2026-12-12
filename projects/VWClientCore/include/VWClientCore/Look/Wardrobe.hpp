#pragma once

#include <VWClientCore/Look/PersonNote.hpp>
#include <VWClientCore/Look/SliderGroup.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <cstdint>
#include <string_view>
#include <vector>

namespace vw::client {

/// What players can choose from, and what each choice does to their look.
class Wardrobe {
public:
    /// `people` is neither null nor empty.
    explicit Wardrobe(PeopleNotes people) : people_(std::move(people)) {}

    struct Colors {
        avatar::LookSlot slot;
        /// As seen on a screen, the one it comes in first.
        std::vector<std::uint32_t> offered;
        std::uint32_t chosen;
    };
    /// For each part of the look that can have another color: skin, hair, eyes and then clothes
    /// from top to bottom. Nothing for a person that this app does not know.
    [[nodiscard]] std::vector<Colors> colors(const avatar::AvatarLook& look) const;

    /// What the person in the look can change of their body and face.
    [[nodiscard]] std::vector<SliderGroup> sliders(const avatar::AvatarLook& look) const;

    /// Skin, hair and eyes that somebody chose stay theirs. Clothes do not, as others wear others,
    /// nor does the form, which counts from the person.
    [[nodiscard]] static avatar::AvatarLook with_person(const avatar::AvatarLook& look, std::string_view name);
    [[nodiscard]] static avatar::AvatarLook with_color(avatar::AvatarLook look, avatar::LookSlot slot,
                                                       std::uint32_t color);

    /// Anybody, in any of the colors that their clothes were made for.
    [[nodiscard]] avatar::AvatarLook surprise(std::uint64_t dice) const;

    [[nodiscard]] const std::vector<PersonNote>& people() const { return *people_; }

private:
    /// Null for a person that this app does not know.
    [[nodiscard]] const PersonNote* note_of(const avatar::AvatarLook& look) const;

    PeopleNotes people_;
};

}  // namespace vw::client
