#include <VWShared/Packets/Objects/ModelList.hpp>

#include <algorithm>

namespace vw::packets {

std::uint16_t ModelList::number_of(const std::optional<things::ModelForm>& model) {
    if (!model) {
        return 0;
    }
    const auto found = std::ranges::find(models_, *model);
    const auto number = static_cast<std::uint16_t>(found - models_.begin() + 1);
    if (found == models_.end()) {
        models_.push_back(*model);
    }
    return number;
}

}  // namespace vw::packets
