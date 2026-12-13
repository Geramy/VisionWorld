#pragma once

#include <VWClientCore/Body/FormedBody.hpp>
#include <VWClientCore/Body/PersonFile.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// What the sliders of a look do to one person, and which part of the look each of their
/// surfaces belongs to: a .vwform file, which tools/avatar/pack_people.py puts beside the
/// .vwperson. Like that one, it is checked as a whole when it is read.
///
///     const auto form = FormFile::read(bytes, person);
///     const auto body = form->apply(person, look);   // about a millisecond; may run anywhere
class FormFile {
public:
    static constexpr std::uint32_t kVersion = 1;

    /// Empty when the file is damaged, of another version, or made for another person.
    static std::optional<FormFile> read(std::span<const std::byte> bytes, const PersonFile& person);

    /// Whether a slider changes this person. Show only those.
    [[nodiscard]] bool has(avatar::LookSlider slider) const;
    /// Nothing for teeth, for example. `surface` counts as in PersonFile::surfaces().
    [[nodiscard]] std::optional<avatar::LookSlot> slot_of(std::size_t surface) const { return slots_[surface]; }
    /// The usual color of what is in a slot, as light and without a tint: wished color
    /// divided by this is the tint. Nothing where nothing can be tinted, such as eyes.
    [[nodiscard]] std::optional<avatar::Vector3> color_of(avatar::LookSlot slot) const;

    /// How many times as far from its middle the trunk is at one end of a slider, without what
    /// only makes bones longer. `person` is the one that this was read for.
    [[nodiscard]] float broader(const PersonFile& person, avatar::LookSlider slider, bool is_high) const;

    /// `person` is the one that this was read for. The look counts from this person: with
    /// all sliders at 0 nothing changes.
    [[nodiscard]] FormedBody apply(const PersonFile& person, const avatar::AvatarLook& look) const;

private:
    /// The eyes and the jaw, which sit elsewhere in another face.
    static constexpr std::size_t kLooseBones = 3;

    /// Comes `step` points after the one before.
    struct Move {
        std::uint16_t step;
        std::array<std::int16_t, 3> offset;
    };
    /// One end of a slider.
    struct Slide {
        std::uint32_t slider;
        std::uint32_t is_high;
        PersonFile::Range moves;
        std::array<avatar::Vector3, kLooseBones> bones;
    };

    FormFile() = default;

    [[nodiscard]] bool is_sound(std::size_t points) const;
    [[nodiscard]] avatar::Vector3 offset_of(const Move& move) const;
    /// How far this end of its slider is pulled, from 0 to 1.
    [[nodiscard]] static float amount_of(const Slide& slide, const avatar::AvatarLook& look);

    std::array<avatar::Vector3, avatar::Skeleton::kSlots.size()> colors_{};
    std::vector<std::optional<avatar::LookSlot>> slots_;
    float move_size_ = 0.0F;
    std::vector<Slide> slides_;
    std::vector<Move> moves_;
};

}  // namespace vw::client
