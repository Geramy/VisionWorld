#pragma once

#include <VWSchemas/common/Thing_generated.h>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Things/ModelForm.hpp>

#include <optional>

namespace vw::packets {

/// Models as they travel in packets and lie in inventories.
struct ModelWire {
    [[nodiscard]] static wire::ModelForm write(const things::ModelForm& model);
    /// Nothing for what cannot be.
    [[nodiscard]] static std::optional<things::ModelForm> read(const wire::ModelForm& model);

    /// What lies in an inventory for it. Always the same for the same model.
    [[nodiscard]] static ByteBuffer bytes_of(const things::ModelForm& model);
    [[nodiscard]] static std::optional<things::ModelForm> read_bytes(ByteView bytes);
};

}  // namespace vw::packets
