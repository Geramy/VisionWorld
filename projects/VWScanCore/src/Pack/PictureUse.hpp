#pragma once

#include <VWScanCore/Model/Model.hpp>
#include <VWScanCore/Pack/PackPage.hpp>
#include <VWScanCore/Pack/PictureSpot.hpp>

#include <array>
#include <vector>

namespace vw::scan {

/// Which part of its pictures a material uses, and how large that is in the world.
struct PictureUse {
    PackPage::Cut cut;
    bool repeats = false;
    /// The used part, across and down.
    std::array<float, 2> metres{};

    /// For each material of the model. Changes the places in the pictures so that 0 to 1 is the cut.
    [[nodiscard]] static std::vector<PictureUse> cut_to_used(Model& model);
    /// No finer than can be seen, and no finer than the picture is.
    [[nodiscard]] PictureWish wish_for(const Pixels& picture) const;
};

}  // namespace vw::scan
