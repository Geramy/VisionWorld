#pragma once

#include <cstddef>

namespace vw::nexus {

/// What the app and the desk agree on.
struct DeskRequest {
    static constexpr const char* kPath = "/v1/code";
    static constexpr std::size_t kMaxAnswerBytes = 1024;
};

}  // namespace vw::nexus
