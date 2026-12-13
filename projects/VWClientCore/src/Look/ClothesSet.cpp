#include <VWClientCore/Look/ClothesSet.hpp>

#include <algorithm>

namespace vw::client {

const ClothesSet* ClothesSet::worn_in(const avatar::AvatarLook& look) {
    const auto number = look.item(avatar::LookSlot::Outfit).id;
    const auto set = std::ranges::find(kClothesSets, number, &ClothesSet::number);
    return set == kClothesSets.end() ? nullptr : &*set;
}

std::string ClothesSet::file_name(std::string_view person) const {
    return std::string{person}.append(".").append(name);
}

}  // namespace vw::client
