#pragma once

#include <VWClientCore/Look/PersonColors.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vw::client {

/// What the app knows of one of the people that came with it, for those who choose.
struct PersonNote {
    struct Piece {
        avatar::LookSlot slot;
        /// Those it was made for, as seen on a screen. The first is the one it comes in.
        std::vector<std::uint32_t> colors;
    };

    static PersonNote of(std::string name, const PersonColors& colors);

    /// The person in the look, in the clothes of the look if they have them. Null for a person
    /// that is not among `all`.
    [[nodiscard]] static const PersonNote* worn_in(const avatar::AvatarLook& look, std::span<const PersonNote> all);

    /// Null when nobody has that name.
    [[nodiscard]] static const PersonNote* named(std::string_view name, std::span<const PersonNote> all);

    /// Of the person, or of one in other clothes; see ClothesSet.
    std::string name;
    std::uint32_t skin = 0;
    std::optional<std::uint32_t> hair;
    std::optional<std::uint32_t> eyes;
    std::vector<Piece> pieces;
    /// Those that change this person. Empty until somebody has drawn what they do.
    std::vector<avatar::LookSlider> sliders{};
};

using PeopleNotes = std::shared_ptr<const std::vector<PersonNote>>;

}  // namespace vw::client
