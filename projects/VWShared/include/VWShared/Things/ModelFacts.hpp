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

/// What the file of a model says about it.
struct ModelFacts {
    [[nodiscard]] bool operator==(const ModelFacts&) const = default;

    ModelForm form{};
    std::vector<ModelPage> pages{};
    std::uint32_t materials = 0;
};

}  // namespace vw::things
