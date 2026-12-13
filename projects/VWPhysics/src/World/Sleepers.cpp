#include <VWPhysics/World/Sleepers.hpp>

namespace vw::physics {

void Sleepers::add(std::uint32_t group, BodyTable& table, std::uint32_t slot) {
    auto& body = table.bodies[slot];
    body.is_asleep = true;
    body.sleep_group = group;
    body.next_asleep = groups_[group].first_member;
    groups_[group].first_member = slot;
    table.flights[slot].speed = {};
    table.flights[slot].spin = {};
}

void Sleepers::add(std::uint32_t group, const Pair& pair) {
    const auto row = pairs_.take();
    pairs_[row] = {pair, groups_[group].first_pair};
    groups_[group].first_pair = row;
}

void Sleepers::wake(BodyTable& table, std::uint32_t slot, std::vector<std::uint32_t>& woken,
                    std::vector<Pair>& pairs) {
    const auto group = table.bodies[slot].sleep_group;
    for (auto member = groups_[group].first_member; member != kNone;) {
        auto& body = table.bodies[member];
        woken.push_back(member);
        member = body.next_asleep;
        body.is_asleep = false;
        body.is_unmet = false;
        body.is_mover = true;
        body.sleep_group = kNone;
        body.next_asleep = kNone;
    }
    for (auto row = groups_[group].first_pair; row != kNone;) {
        pairs.push_back(pairs_[row].pair);
        const auto next = pairs_[row].next;
        pairs_.give_back(row);
        row = next;
    }
    groups_.give_back(group);
}

}  // namespace vw::physics
