#pragma once

#include <string>

namespace vw::bucket {

/// What opens a bucket. Never shown or logged.
struct BucketKeys {
    std::string id;
    std::string secret;
};

}  // namespace vw::bucket
