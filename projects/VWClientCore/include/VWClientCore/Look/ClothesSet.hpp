#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>

#include <array>
#include <string>
#include <string_view>

namespace vw::client {

/// Clothes that somebody puts on instead of all that they came with. A look names them by a
/// number in the slot "outfit", which never gets another meaning.
struct ClothesSet {
    avatar::LookItemId number;
    /// The people who have it are in files such as ada.beach.vwperson.
    std::string_view name;
    std::string_view title;

    /// Null for someone in their own clothes, or in some that this app does not know.
    [[nodiscard]] static const ClothesSet* worn_in(const avatar::AvatarLook& look);

    /// What the note and the files of that person in these clothes are called.
    [[nodiscard]] std::string file_name(std::string_view person) const;
    [[nodiscard]] static bool is_file_name(std::string_view name) { return name.find('.') != std::string_view::npos; }
};

inline constexpr std::array kClothesSets{
    ClothesSet{avatar::LookItemId{200}, "beach", "Beach clothes"},
};

}  // namespace vw::client
