#include <VWServer/Ownership/LandNames.hpp>

namespace vw::server {
namespace {

std::string name_in(const auto& shelf, auto id) {
    const auto* found = shelf.find(id);
    return found == nullptr ? std::string{} : found->name;
}

}  // namespace

std::string LandNames::of(const land::LandOwner& owner) const {
    if (const auto* group = std::get_if<GroupId>(&owner)) {
        return name_in(books_.people.groups(), *group);
    }
    return name_in(books_.people.people(), std::get<PersonId>(owner));
}

std::string LandNames::of(const land::Subject& subject) const {
    if (const auto* person = std::get_if<PersonId>(&subject)) {
        return name_in(books_.people.people(), *person);
    }
    if (const auto* members = std::get_if<land::GroupMembers>(&subject)) {
        return name_in(books_.people.groups(), members->group);
    }
    if (const auto* neighbours = std::get_if<land::Neighbours>(&subject)) {
        const auto city = name_in(books_.land.cities(), neighbours->region);
        return city.empty() ? name_in(books_.regions.regions(), neighbours->region) : city;
    }
    return {};
}

}  // namespace vw::server
