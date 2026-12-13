#include <VWServer/Loose/HolderNews.hpp>

#include <cstdint>
#include <utility>

namespace vw::server {

void HolderNews::look(std::span<const loose::Hold> holds) {
    changed_.clear();
    std::vector<wire::LooseHolder> now;
    now.reserve(holds.size());
    auto old = last_.begin();
    const auto skip_to = [&](std::uint32_t thing) {
        for (; old != last_.end() && old->thing() < thing; ++old) {
            changed_.push_back(nobody_has(physics::BodyId{old->thing()}));
        }
    };
    for (const auto& hold : holds) {
        const auto row = row_of(hold);
        skip_to(row.thing());
        const bool was_held = old != last_.end() && old->thing() == row.thing();
        if (!was_held || old->player() != row.player() || old->hand() != row.hand()) {
            changed_.push_back(row);
        }
        old += was_held ? 1 : 0;
        now.push_back(row);
    }
    skip_to(UINT32_MAX);
    last_ = std::move(now);
}

wire::LooseHolder HolderNews::row_of(const loose::Hold& hold) {
    return {static_cast<std::uint64_t>(hold.who), static_cast<std::uint32_t>(hold.thing),
            static_cast<std::uint8_t>(hold.hand)};
}

wire::LooseHolder HolderNews::nobody_has(physics::BodyId thing) {
    return {0, static_cast<std::uint32_t>(thing), 0};
}

}  // namespace vw::server
