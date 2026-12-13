#include <VWClientCore/Ownership/Visitors.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {
namespace {

using land::Action;

land::Grant given_to(const land::LandAccess& access, const land::Subject& subject) {
    const auto found = std::ranges::find(access.given, subject, &land::LandAccess::Given::to);
    return found == access.given.end() ? land::Grant{} : found->grant;
}

bool may_enter(const land::LandAccess& access, const land::Subject& subject) {
    return given_to(access, subject).actions.contains(Action::Enter);
}

}  // namespace

Visitors visitors_of(const land::LandAccess& access) {
    if (may_enter(access, land::Everyone{})) {
        return Visitors::Everyone;
    }
    return may_enter(access, land::OwnersFriends{}) ? Visitors::Friends : Visitors::Nobody;
}

std::vector<land::GiveRight> requests_for(const land::LandAccess& access, Visitors wanted) {
    std::vector<land::GiveRight> requests;
    const auto let = [&](const land::Subject& subject, bool may_come) {
        const auto before = given_to(access, subject);
        const auto wish = may_come
                              ? land::Grant{before.actions | land::ActionSet{Action::Enter}, {}}
                              : land::Grant{};
        if (before != wish) {
            requests.push_back({.area = access.area, .to = subject, .grant = wish});
        }
    };
    // Friends first, so that nobody who may stay is out for a moment.
    if (wanted != Visitors::Everyone) {
        let(land::OwnersFriends{}, wanted == Visitors::Friends);
    }
    let(land::Everyone{}, wanted == Visitors::Everyone);
    return requests;
}

std::string_view in_words(Visitors visitors) {
    switch (visitors) {
        case Visitors::Everyone:
            return "Everyone may come here now.";
        case Visitors::Friends:
            return "Of all visitors, only friends may come here now.";
        case Visitors::Nobody:
            return "Only people with a right of their own may come here now.";
    }
    return "";
}

land::LandAccess after(const land::GiveRight& change, land::LandAccess access, std::string name) {
    const auto found = std::ranges::find(access.given, change.to, &land::LandAccess::Given::to);
    if (change.grant.actions.empty()) {
        if (found != access.given.end()) {
            access.given.erase(found);
        }
    } else if (found != access.given.end()) {
        found->grant = change.grant;
    } else {
        access.given.push_back({change.to, change.grant, std::move(name)});
    }
    return access;
}

}  // namespace vw::client
