#include <VWServer/Ownership/AccessReader.hpp>

#include <VWServer/Ownership/LandNames.hpp>

namespace vw::server {

land::Outcome<land::LandAccess> AccessReader::read(PersonId by, AreaId id, land::Time now) const {
    const auto* area = books_.land.areas().find(id);
    if (area == nullptr) {
        return land::Refusal::NoSuchArea;
    }
    if (!permissions_.explain_on(*area, by, land::Action::Manage, now)) {
        return land::Refusal::NotYours;
    }
    const auto list = books_.access.of(id).without_ended(now);
    const LandNames names{books_};
    land::LandAccess access{.area = id, .given = {}, .bans = {}};
    for (const auto& [to, grant] : list.grants) {
        access.given.push_back({.to = to, .grant = grant, .name = names.of(to)});
    }
    for (const auto& [person, term] : list.bans) {
        access.bans.push_back(
            {.person = person, .term = term, .name = names.of(land::LandOwner{person})});
    }
    return access;
}

}  // namespace vw::server
