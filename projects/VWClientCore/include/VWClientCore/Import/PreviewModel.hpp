#pragma once

#include <VWClientCore/Import/PreviewFacts.hpp>

#include <cstdint>
#include <memory>

namespace vw::client {

/// What a device draws of a model. Only those who draw know it.
struct ModelDrawing;

/// A file that was read and can be shown, but is not imported.
struct PreviewModel {
    /// Differs from one to the next.
    std::uint32_t number = 0;
    PreviewFacts facts{};
    /// Metres for each unit of the file, to begin with.
    float scale = 1.0F;
    std::shared_ptr<const ModelDrawing> drawing{};
};

}  // namespace vw::client
