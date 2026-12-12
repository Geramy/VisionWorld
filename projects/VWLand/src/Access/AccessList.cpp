#include <VWLand/Access/AccessList.hpp>

#include <algorithm>

namespace vw::land {
namespace {

Term shorter(const Term& one, const Term& other) {
    if (!one.until || !other.until) {
        return one.until ? one : other;
    }
    return {std::min(*one.until, *other.until)};
}

Term longer(const Term& one, const Term& other) {
    return one.until && other.until ? Term{std::max(*one.until, *other.until)} : Term{};
}

}  // namespace

AccessList AccessList::narrowed_by(const AccessList& other) const {
    AccessList result{.area = area, .grants = {}, .bans = bans};
    for (const auto& [subject, grant] : grants) {
        const auto match = other.grants.find(subject);
        if (match == other.grants.end()) {
            continue;
        }
        const Grant both{grant.actions & match->second.actions,
                         shorter(grant.term, match->second.term)};
        if (!both.actions.empty()) {
            result.grants.emplace(subject, both);
        }
    }
    for (const auto& [person, term] : other.bans) {
        const auto [ban, is_new] = result.bans.emplace(person, term);
        ban->second = is_new ? term : longer(ban->second, term);
    }
    return result;
}

AccessList AccessList::without_ended(Time now) const {
    auto result = *this;
    std::erase_if(result.grants, [&](const auto& entry) { return !entry.second.term.holds_at(now); });
    std::erase_if(result.bans, [&](const auto& entry) { return !entry.second.holds_at(now); });
    return result;
}

}  // namespace vw::land
