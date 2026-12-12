#pragma once

#include <VWShared/Chat/Refusal.hpp>

#include <string>

namespace vw::client {

/// What the app says about messages, in English. The app translates it.
struct ChatWords {
    /// Why one was not sent.
    [[nodiscard]] static std::string about(chat::Refusal why);
};

}  // namespace vw::client
