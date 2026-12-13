#pragma once

#include <string>

namespace vw::client {

/// How much of its stack the calling thread has ever used, to the next page. A thread that
/// needs more than it has ends the app.
class StackUse {
public:
    [[nodiscard]] static std::string in_words();
};

}  // namespace vw::client
