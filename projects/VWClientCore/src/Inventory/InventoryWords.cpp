#include <VWClientCore/Inventory/InventoryWords.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>

namespace vw::client {

std::string InventoryWords::about(land::Refusal why) {
    switch (why) {
        case land::Refusal::NoSuchPerson:
            return "Sign in first. Nothing can be kept for guests.";
        case land::Refusal::TooMany:
            return "There is no room for so many things.";
        case land::Refusal::RightNotHeld:
            return "The one who made this does not allow it.";
        default:
            return std::string{in_words(why)};
    }
}

std::string InventoryWords::about(const InventoryOutcome& outcome) {
    if (outcome.is_lost) {
        return "The connection was lost. Look if it was saved, and try again.";
    }
    return outcome.refusal ? about(*outcome.refusal) : std::string{};
}

}  // namespace vw::client
