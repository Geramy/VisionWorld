#pragma once

#include <VWScanCore/Model/Model.hpp>
#include <VWScanCore/Pack/ModelPack.hpp>
#include <VWScanCore/Pack/Pixels.hpp>

#include <span>
#include <vector>

namespace vw::scan {

/// Cuts the pictures of a model to what it uses, makes them as large as can be seen, and
/// paints them on shared pages.
class PackMaker {
public:
    /// `pictures` are those of the model, unpacked; one without points could not be read.
    /// Moves the model's places in its pictures to what is left of them.
    [[nodiscard]] static ModelPack make(Model& model, std::span<const Pixels> pictures);

    struct Thing {
        Model& model;
        std::vector<Pixels> pictures;
    };
    /// Things that are seen together share their pages. Each pack has only the pages that its
    /// thing needs; equal pages have equal content.
    [[nodiscard]] static std::vector<ModelPack> make_shared(std::span<const Thing> things);
};

}  // namespace vw::scan
