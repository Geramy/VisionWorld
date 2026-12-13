#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Things/ModelFacts.hpp>

#include <optional>

namespace vw::server {

/// Whether a stranger's file is what it says, and safe to show to everyone.
struct FileCheck {
    /// A chip shows any block of 16 bytes as some colours, so only the length can be wrong.
    [[nodiscard]] static bool is_page(ByteView content);
    /// Nothing for what is no good model. Takes milliseconds for a large one, so not on the
    /// thread of the world.
    [[nodiscard]] static std::optional<things::ModelFacts> model_in(ByteView content);
    /// Nothing for what is no painted skin as this world knows them.
    [[nodiscard]] static std::optional<things::ModelFacts> skin_in(ByteView content);
};

}  // namespace vw::server
