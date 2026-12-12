#pragma once

#include <VWLand/Core/KeyHash.hpp>
#include <VWShared/Core/Ids.hpp>

#include <set>
#include <unordered_map>

namespace vw::land {

/// Whom each person has something to do with, so that nobody has to look through all.
class PersonLinks {
public:
    void add(PersonId from, PersonId to) { links_[from].insert(to); }
    /// Safe for a link that is not there.
    void remove(PersonId from, PersonId to) {
        const auto found = links_.find(from);
        if (found != links_.end() && found->second.erase(to) > 0 && found->second.empty()) {
            links_.erase(found);
        }
    }

    /// The reference holds until the next change.
    [[nodiscard]] const std::set<PersonId>& of(PersonId person) const {
        static const std::set<PersonId> kNobody;
        const auto found = links_.find(person);
        return found == links_.end() ? kNobody : found->second;
    }

private:
    std::unordered_map<PersonId, std::set<PersonId>, KeyHash> links_;
};

}  // namespace vw::land
