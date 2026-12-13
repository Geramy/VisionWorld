#include <VWLoose/News/LooseNews.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>

#include <algorithm>
#include <functional>

namespace vw::loose {
namespace {

/// How many ticks may pass between two words about a moving thing, with room for all.
[[nodiscard]] float wanted_ticks(double metres) {
    if (metres < 12.0) {
        return 3.0F;
    }
    return metres < 25.0 ? 5.0F : 10.0F;
}

/// The most urgent ones first, and no more than `most`.
template <typename Dues>
void keep(Dues& dues, std::size_t most) {
    const auto more_urgent = [](const auto& a, const auto& b) {
        return a.urgency != b.urgency ? a.urgency > b.urgency : a.thing < b.thing;
    };
    if (dues.size() > most) {
        std::ranges::nth_element(dues, dues.begin() + static_cast<std::ptrdiff_t>(most),
                                 more_urgent);
        dues.resize(most);
    }
    std::ranges::sort(dues, more_urgent);
}

}  // namespace

void LooseNews::look(const physics::WorldState& world, const globe::Place& eyes,
                     std::uint32_t tick) {
    exact_.clear();
    moves_.clear();
    gone_.clear();
    find_due(world, eyes, tick);
    keep(new_ones_, kMostExact);
    keep(due_, kMostMoves);
    for (const auto& due : new_ones_) {
        const auto view = *world.look_at(due.thing);
        known_[due.thing] = {tick, view.is_asleep};
        exact_.push_back(view);
    }
    for (const auto& due : due_) {
        known_[due.thing].last_told = tick;
        moves_.push_back(*world.look_at(due.thing));
    }
    constexpr std::uint32_t kTicksBetween = 30;
    if (tick % kTicksBetween == 0) {
        forget_far(world, eyes);
    }
}

void LooseNews::find_due(const physics::WorldState& world, const globe::Place& eyes,
                         std::uint32_t tick) {
    new_ones_.clear();
    due_.clear();
    constexpr physics::Real3 kView{kViewMetres, kViewMetres, kViewMetres};
    world.each_near(
        physics::Bounds::around(eyes, kView, kView),
        [&](const physics::Body& body, const physics::Stand& stand) {
            if (!body.is_free()) {
                return;
            }
            const auto metres = (stand.place - eyes).length();
            const auto found = known_.find(body.card.body);
            if (found == known_.end() || (body.is_asleep && !found->second.is_at_rest)) {
                new_ones_.push_back({-static_cast<float>(metres), body.card.body});
                return;
            }
            auto& known = found->second;
            if (body.is_asleep) {
                return;
            }
            known.is_at_rest = false;
            const auto urgency =
                static_cast<float>(tick - known.last_told) / wanted_ticks(metres);
            if (urgency >= 1.0F) {
                due_.push_back({urgency, body.card.body});
            }
        });
}

void LooseNews::forget_far(const physics::WorldState& world, const globe::Place& eyes) {
    std::erase_if(known_, [&](const auto& one) {
        const auto view = world.look_at(one.first);
        if (view && (view->place - eyes).length() < kForgetMetres) {
            return false;
        }
        gone_.push_back(one.first);
        return true;
    });
    std::ranges::sort(gone_);
}

}  // namespace vw::loose
