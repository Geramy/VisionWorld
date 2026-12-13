#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace vw::files {

/// What a bucket says about one of its files.
struct BucketEntry {
    std::string name;
    std::uint64_t size = 0;
    std::chrono::sys_seconds changed_at{};
};

}  // namespace vw::files
