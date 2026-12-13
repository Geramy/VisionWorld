#pragma once

#include <VWShared/Things/ModelForm.hpp>

#include <cstdint>
#include <vector>

namespace vw::things {

/// The file with one or more pictures of a model. Other models may use the same.
struct ModelPage {
    [[nodiscard]] bool operator==(const ModelPage&) const = default;

    Sha256::Digest file{};
    std::uint32_t bytes = 0;
};

/// The numbers are stored, so never change what one means.
enum class ModelKind : std::uint8_t {
    Thing = 0,
    /// A painted skin. It has pages, and neither triangles nor a size.
    Skin = 1,
};

/// What the file of a model says about it.
struct ModelFacts {
    [[nodiscard]] bool operator==(const ModelFacts&) const = default;

    ModelForm form{};
    std::vector<ModelPage> pages{};
    std::uint32_t materials = 0;
    ModelKind kind = ModelKind::Thing;
};

}  // namespace vw::things
