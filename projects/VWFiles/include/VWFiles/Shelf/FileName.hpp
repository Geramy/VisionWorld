#pragma once

#include <VWShared/Core/Sha256.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace vw::files {

/// A file is named after what is in it.
using FileHash = Sha256::Digest;

/// The hash in 64 small letters and digits.
struct FileName {
    [[nodiscard]] static std::string of(const FileHash& hash);
    [[nodiscard]] static std::optional<FileHash> read(std::string_view name);
};

}  // namespace vw::files
