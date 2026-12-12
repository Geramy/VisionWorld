#include <VWClientCore/Friends/FriendWords.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>

namespace vw::client {

std::string FriendWords::about(land::Refusal why) {
    switch (why) {
        case land::Refusal::NoSuchPerson:
            return "You can only ask people you can see, or who are in a group with you.";
        case land::Refusal::TooOften:
            return "You have asked many people just now. Try again in a minute.";
        case land::Refusal::TooMany:
            return "There is no room for more. Remove someone first, or ask them another time.";
        case land::Refusal::AlreadyMember:
        case land::Refusal::NotMember:
            return "That has already been done.";
        default:
            return std::string{in_words(why)};
    }
}

std::string FriendWords::about(const land::FriendPresence& presence) {
    if (!presence.is_online) {
        return "Not here now";
    }
    if (!presence.city) {
        return "In the world";
    }
    return presence.city_name.empty() ? "In the open country" : "In " + presence.city_name;
}

}  // namespace vw::client
