#include <VWClientCore/World/TravelWords.hpp>

namespace vw::client {

std::string_view why_not(packets::TravelResult result) {
    switch (result) {
        case packets::TravelResult::Granted:
            return {};
        case packets::TravelResult::TooSoon:
            return "You jumped a moment ago. Wait a little.";
        case packets::TravelResult::NowhereToStand:
            return "There is no room to stand there.";
        case packets::TravelResult::NotAllowed:
            return "The owner of that land does not let you in.";
        case packets::TravelResult::PersonNotHere:
            return "They are not here any more.";
    }
    return "You cannot go there now.";
}

}  // namespace vw::client
