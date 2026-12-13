#include <VWLoose/World/TouchRules.hpp>

#include <algorithm>

namespace vw::loose {

std::vector<physics::BodyId> TouchRules::over(std::uint32_t tick) {
    std::vector<physics::BodyId> things;
    std::erase_if(excused_, [&](const auto& one) {
        const auto& [thing, excuse] = one;
        if (excuse.last_tick >= tick) {
            return false;
        }
        things.push_back(thing);
        return true;
    });
    std::ranges::sort(things);
    return things;
}

bool TouchRules::do_may_touch(const physics::BodyCard& a, const physics::BodyCard& b) const {
    const bool is_a_person = a.kind == LooseCatalogue::kPerson;
    const bool is_b_person = b.kind == LooseCatalogue::kPerson;
    if (is_a_person && is_b_person) {
        return false;
    }
    return !(is_a_person && is_excused(b.body, a.body)) &&
           !(is_b_person && is_excused(a.body, b.body));
}

bool TouchRules::is_excused(physics::BodyId thing, physics::BodyId person) const {
    const auto found = excused_.find(thing);
    return found != excused_.end() && found->second.person == person;
}

}  // namespace vw::loose
