#pragma once

#include <VWShared/Chat/Audience.hpp>

#include <string>

namespace vw::client {

/// Something the player wants to say. The text must be a valid MessageText.
struct ChatDraft {
    chat::Audience audience;
    std::string text;
};

}  // namespace vw::client
