#pragma once

#include <VWShared/Chat/Refusal.hpp>

#include <optional>
#include <string>

namespace vw::client {

/// What the app says about messages, in English. The app translates it.
struct ChatWords {
    /// Why one was not sent.
    [[nodiscard]] static std::string about(chat::Refusal why);
    /// What the server said to a report.
    [[nodiscard]] static std::string about_report(std::optional<chat::Refusal> refusal);
    static constexpr const char* kLost =
        "Not read in 30 days, so it is gone.";
};

}  // namespace vw::client
