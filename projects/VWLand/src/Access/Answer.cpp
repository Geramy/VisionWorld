#include <VWLand/Access/Answer.hpp>

namespace vw::land {

std::string_view describe(Reason reason) {
    switch (reason) {
        case Reason::NoSuchPerson: return "there is no such person";
        case Reason::NoSuchPlace: return "there is no such place";
        case Reason::Suspended: return "the account is suspended";
        case Reason::OpenSky: return "everyone may fly this high";
        case Reason::PublicRoad: return "this is a public road";
        case Reason::Owner: return "the land is theirs";
        case Reason::BannedFromCity: return "they are banned from the city";
        case Reason::BannedFromArea: return "they are banned from this land";
        case Reason::BeyondCityLimits: return "it is beyond the limits of the city";
        case Reason::OwnerGone: return "the owner of this land is no more";
        case Reason::GivenToPerson: return "the right was given to them";
        case Reason::GivenToGroup: return "the right was given to their group";
        case Reason::GroupRole: return "their role in the group that owns the land allows it";
        case Reason::GivenToFriends: return "the right was given to friends of the owner";
        case Reason::GivenToNeighbours: return "the right was given to landowners nearby";
        case Reason::GivenToEveryone: return "the right was given to everyone";
        case Reason::Unclaimed: return "nobody owns this land";
        case Reason::NotGiven: return "nobody gave them the right";
    }
    return "unknown";
}

}  // namespace vw::land
