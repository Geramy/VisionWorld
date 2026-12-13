#pragma once

#include <VWBucket/Sign/BucketKeys.hpp>

#include <filesystem>
#include <optional>
#include <string>

namespace vw::bucket {

/// Where a bucket is and what opens it. Any S3 will do.
struct BucketSettings {
    /// From the file that VW_BUCKET_FILE names. Empty when it is not set: then there is no bucket.
    [[nodiscard]] static std::optional<BucketSettings> from_environment();

    /// A file with the lines address=, region=, bucket=, key= and secret=. Throws
    /// std::runtime_error for one that others can read or that lacks one of them, and never says
    /// what is in it.
    [[nodiscard]] static BucketSettings from_file(const std::filesystem::path& file);

    /// With http:// or https://, and the port if it is an unusual one.
    std::string address;
    std::string region;
    std::string bucket;
    BucketKeys keys;
};

}  // namespace vw::bucket
