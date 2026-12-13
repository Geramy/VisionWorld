#pragma once

#include <VWClientCore/Body/PersonFile.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Which colors one of the people that came with the app has, part by part, and what it
/// takes to turn them into those of a look.
class PersonColors {
public:
    /// Pieces of clothing count from 1 as in PersonFile::Surface. 0 never changes.
    static constexpr std::size_t kSkin = PersonFile::kMaxPieces + 1;
    static constexpr std::size_t kHair = kSkin + 1;
    static constexpr std::size_t kBrows = kHair + 1;
    /// Only the irises count for its average.
    static constexpr std::size_t kEyes = kBrows + 1;
    static constexpr std::size_t kParts = kEyes + 1;

    /// What a point looks like: its light, and how solid it is there, from 0 to 1.
    struct Seen {
        avatar::Vector3 light;
        float solid;
    };
    /// Multiplies what a part looks like, or is what it looks like on average instead.
    struct Dye {
        avatar::Vector3 color;
        bool replaces;

        friend bool operator==(const Dye&, const Dye&) = default;
    };
    using Dyes = std::array<Dye, kParts>;

    /// The part that each surface belongs to.
    static std::vector<std::size_t> parts_of(const PersonFile& file);

    PersonColors() = default;
    /// `seen` holds the points of the first level.
    PersonColors(const PersonFile& file, std::span<const Seen> seen);

    /// The skin also gets a color when only the hair has a new one, as beards are part of its
    /// picture.
    [[nodiscard]] Dyes dyes_for(const avatar::AvatarLook& look) const;

    /// The eyes of someone who chose a skin, but not eyes: light ones look lifeless in very
    /// dark skin, so those get darker. Colors are as seen on a screen.
    [[nodiscard]] static std::uint32_t eyes_for(std::uint32_t own, std::uint32_t skin);

    /// The color of beards and of the skin under the hair.
    [[nodiscard]] avatar::Vector3 growth_for(const avatar::AvatarLook& look) const;

    /// What a part looks like on average, without any dye. Nothing for what is not there.
    [[nodiscard]] const std::optional<avatar::Vector3>& average(std::size_t part) const { return averages_[part]; }
    /// Where each piece of clothing is worn, from number 1 on.
    [[nodiscard]] const std::vector<avatar::LookSlot>& slots() const { return slots_; }
    [[nodiscard]] const std::vector<PersonFile::Piece>& pieces() const { return pieces_; }

private:
    [[nodiscard]] avatar::Vector3 piece_dye(std::size_t part, std::uint32_t tint) const;
    [[nodiscard]] avatar::Vector3 color(std::size_t part, std::uint32_t tint) const;

    std::array<std::optional<avatar::Vector3>, kParts> averages_{};
    std::vector<avatar::LookSlot> slots_;
    std::vector<PersonFile::Piece> pieces_;
};

}  // namespace vw::client
