#pragma once

#include <VWClientCore/Body/PersonFile.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <array>
#include <cstddef>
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
    static constexpr std::size_t kParts = kBrows + 1;
    using Dyes = std::array<avatar::Vector3, kParts>;

    /// The part that each surface belongs to.
    static std::vector<std::size_t> parts_of(const PersonFile& file);

    PersonColors() = default;
    /// `pictures` holds the average light of the picture of each surface, white for none.
    PersonColors(const PersonFile& file, std::span<const avatar::Vector3> pictures);

    /// What the light of each part is multiplied by.
    [[nodiscard]] Dyes dyes_for(const avatar::AvatarLook& look) const;

    /// What a part looks like on average, without any dye. Nothing for what is not there.
    [[nodiscard]] const std::optional<avatar::Vector3>& average(std::size_t part) const { return averages_[part]; }
    /// Where each piece of clothing is worn, from number 1 on.
    [[nodiscard]] const std::vector<avatar::LookSlot>& slots() const { return slots_; }
    [[nodiscard]] const std::vector<PersonFile::Piece>& pieces() const { return pieces_; }

private:
    [[nodiscard]] avatar::Vector3 dye(std::size_t part, std::uint32_t tint) const;

    std::array<std::optional<avatar::Vector3>, kParts> averages_{};
    std::vector<avatar::LookSlot> slots_;
    std::vector<PersonFile::Piece> pieces_;
};

}  // namespace vw::client
