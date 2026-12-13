#include <VWLoose/World/People.hpp>

namespace vw::loose {

People::Person& People::stand(PlayerId who, const globe::Place& feet) {
    const auto [place, is_new] = people_.try_emplace(who);
    auto& person = place->second;
    if (is_new) {
        if (free_.empty()) {
            person.body =
                physics::BodyId{kFirstBody + static_cast<std::uint32_t>(people_.size() - 1)};
        } else {
            person.body = free_.back();
            free_.pop_back();
        }
    }
    constexpr double kFurthestInATick = 2.0;
    const bool has_jumped = is_new || (feet - person.feet).length() > kFurthestInATick;
    person.before = has_jumped ? feet : person.feet;
    person.feet = feet;
    return person;
}

People::Person* People::find(PlayerId who) {
    const auto found = people_.find(who);
    return found == people_.end() ? nullptr : &found->second;
}

void People::leave(PlayerId who) {
    if (const auto* person = find(who)) {
        free_.push_back(person->body);
        people_.erase(who);
    }
}

}  // namespace vw::loose
