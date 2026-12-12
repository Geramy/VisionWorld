#include <VWServer/Nature/LandSquare.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {

bool LandSquare::is_ready(AreaLibrary& library, AreaLibrary::Need need) const {
    const auto& areas = library.plan().areas();
    for (const auto looks : {kFirstLooks, kLooks}) {
        auto ids = look(areas, looks);
        const auto is_certain = ids.size() == 1;
        std::ranges::sort(ids);
        const auto again = std::ranges::unique(ids);
        ids.erase(again.begin(), again.end());
        auto is_ready = true;
        for (const auto& id : ids) {
            // Asks for all that are missing, not only for the first.
            is_ready = library.find(id, need) != nullptr && is_ready;
        }
        if (!is_ready) {
            return false;
        }
        if (is_certain) {
            return true;
        }
    }
    return true;
}

void LandSquare::take_areas(AreaLibrary& library) {
    const auto ids = look(library.plan().areas(), kLooks);
    areas_.clear();
    areas_.reserve(ids.size());
    for (std::size_t i = 0; i < ids.size(); ++i) {
        areas_.push_back(i > 0 && ids[i] == ids[i - 1] ? areas_.back() : library.get(ids[i]));
    }
}

double LandSquare::height(double x, double z) {
    if (areas_.size() == 1) {
        return areas_.front()->height(x, z, memory_);
    }
    constexpr auto kPatches = static_cast<double>(kLooks - 1);
    const auto column = static_cast<std::size_t>(std::floor((x - x_) / side_ * kPatches + 0.5));
    const auto row = static_cast<std::size_t>(std::floor((z - z_) / side_ * kPatches + 0.5));
    return areas_[row * kLooks + column]->height(x, z, memory_);
}

std::vector<LandAreaId> LandSquare::look(const LandAreas& areas, std::size_t looks) const {
    const auto middle = areas.at(x_ + 0.5 * side_, z_ + 0.5 * side_);
    // From the middle to a corner, on ground that is bent by up to 1.4 metres for each.
    if (middle.to_border > 0.71 * 2.4 * side_) {
        return {middle.area.id};
    }
    std::vector<LandAreaId> ids;
    ids.reserve(looks * looks);
    const auto apart = side_ / static_cast<double>(looks - 1);
    for (std::size_t row = 0; row < looks; ++row) {
        for (std::size_t column = 0; column < looks; ++column) {
            ids.push_back(areas.at(x_ + static_cast<double>(column) * apart,
                                   z_ + static_cast<double>(row) * apart).area.id);
        }
    }
    return ids;
}

}  // namespace vw::server
