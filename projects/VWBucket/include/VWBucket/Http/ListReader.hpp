#pragma once

#include <VWFiles/Bucket/BucketEntry.hpp>

#include <chrono>
#include <optional>
#include <string_view>
#include <vector>

namespace vw::bucket {

/// Reads what S3 answers when asked for the names in a bucket.
struct ListReader {
    /// Throws files::BucketTrouble for what is no such list.
    [[nodiscard]] static std::vector<files::BucketEntry> read(std::string_view answer);
    /// 2026-12-13T16:15:31.000Z
    [[nodiscard]] static std::optional<std::chrono::sys_seconds> time(std::string_view text);
};

}  // namespace vw::bucket
