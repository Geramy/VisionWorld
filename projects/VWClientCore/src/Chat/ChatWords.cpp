#include <VWClientCore/Chat/ChatWords.hpp>

namespace vw::client {

std::string ChatWords::about(chat::Refusal why) {
    switch (why) {
        case chat::Refusal::GuestsOnlyRead:
            return "Guests can only read.";
        case chat::Refusal::TooOften:
            return "Not sent: you write very fast. Wait a moment.";
        case chat::Refusal::NotFriends:
            return "Not sent: you are not friends.";
        case chat::Refusal::NotInGroup:
            return "Not sent: you are not in this group.";
        case chat::Refusal::Busy:
            return "Not sent. Try again in a moment.";
        case chat::Refusal::Full:
            return "Not sent: many messages wait for them already.";
    }
    return "Not sent.";
}

std::string ChatWords::about_report(std::optional<chat::Refusal> refusal) {
    if (!refusal) {
        return "Thank you. People will look at it.";
    }
    return *refusal == chat::Refusal::TooOften
               ? "You have reported a lot just now. Try again in ten minutes."
               : "That did not arrive. Try again in a moment.";
}

}  // namespace vw::client
