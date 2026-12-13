#pragma once

#include <VWShared/Things/ModelForm.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::packets {

/// The models that one packet names, each once.
class ModelList {
public:
    /// What a `ThingBody` says for it.
    [[nodiscard]] std::uint16_t number_of(const std::optional<things::ModelForm>& model);
    [[nodiscard]] const std::vector<things::ModelForm>& models() const { return models_; }

private:
    std::vector<things::ModelForm> models_;
};

}  // namespace vw::packets
