#include <VWLoose/News/LooseMoveWire.hpp>
#include <VWLoose/News/LooseNews.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <vector>

/// What loose things cost a server: so many people who walk about and carry something, and so
/// many things that are kept moving, all within 60 m. Arguments: people, things, seconds.
namespace {

using namespace vw;
using Clock = std::chrono::steady_clock;

class LevelLand : public physics::IGround<LevelLand> {
public:
    static constexpr physics::PartId kId{20};

private:
    friend class physics::IGround<LevelLand>;
    [[nodiscard]] bool do_heights(const physics::GroundWindow&, std::span<float> heights) const {
        std::ranges::fill(heights, 0.0F);
        return true;
    }
};

void print(const char* what, std::vector<double>& taken) {
    std::ranges::sort(taken);
    std::printf("%-22s median %.3f ms, 95 %% %.3f, worst %.3f\n", what, taken[taken.size() / 2],
                taken[taken.size() * 95 / 100], taken.back());
}

double milliseconds_since(Clock::time_point began) {
    return std::chrono::duration<double, std::milli>(Clock::now() - began).count();
}

}  // namespace

int main(int argc, char** argv) {
    const auto people = argc > 1 ? static_cast<unsigned>(std::atoi(argv[1])) : 20U;
    const auto things = argc > 2 ? static_cast<unsigned>(std::atoi(argv[2])) : 200U;
    const auto ticks = 30 * (argc > 3 ? std::atoi(argv[3]) : 60);
    const auto frame = globe::LocalFrame::facing_north(
        globe::Place::above(globe::Vector{0.36, 0.48, 0.8}, 0.0));
    const auto on_spiral = [](unsigned i, unsigned count, double furthest) {
        const auto away = furthest * std::sqrt((i + 0.5) / count);
        return globe::Vector{away * std::cos(2.4 * i), 0.0, away * std::sin(2.4 * i)};
    };

    loose::LooseWorld<LevelLand> world{LevelLand{}};
    for (unsigned i = 0; i < things; ++i) {
        const auto kind = i % 2 == 0 ? loose::LooseKind::Ball : loose::LooseKind::Crate;
        const auto place = on_spiral(i, things, 30.0) + globe::Vector{0.0, 0.25, 0.0};
        static_cast<void>(world.put({.card = {physics::BodyId{i + 1},
                                              loose::LooseCatalogue::number(kind)},
                                     .place = frame.at(place)}));
    }
    std::vector<loose::LooseNews> news(people);
    std::vector<double> physics_taken;
    std::vector<double> news_taken;
    std::size_t moves = 0;
    std::size_t awake = 0;
    std::size_t held = 0;
    for (int tick = 1; tick <= ticks; ++tick) {
        const auto began = Clock::now();
        std::vector<globe::Place> feet;
        for (unsigned i = 0; i < people; ++i) {
            const PlayerId who{i + 1};
            const auto angle = 0.02 * tick + i;
            const auto walk = globe::Vector{3.0 * std::cos(angle), 0.0, 3.0 * std::sin(angle)};
            const auto place = on_spiral(i, people, 25.0) + walk;
            feet.push_back(frame.at(place));
            world.stand(who, feet.back());
            const physics::BodyId own{i + 1};
            if (tick % 30 == 0 && i < things) {
                static_cast<void>(world.take(who, loose::Hand::Right, own));
            }
            physics::Pull pull;
            pull.place = frame.at(place + globe::Vector{0.4, 1.1, 0.0});
            world.wish(who, loose::Hand::Right, pull);
        }
        for (unsigned i = static_cast<unsigned>(tick) % 15; i < things; i += 15) {
            const auto way = globe::Vector{std::sin(tick + 1.7 * i), 1.2, std::cos(tick + 1.7 * i)};
            const auto strength = i % 2 == 0 ? 1.0 : 14.0;
            world.push(physics::BodyId{i + 1},
                       physics::Real3::from(frame.turn_to(way) * strength));
        }
        world.tick();
        physics_taken.push_back(milliseconds_since(began));
        awake += world.state().memory().awake.size();

        const auto wrote = Clock::now();
        for (unsigned i = 0; i < people; ++i) {
            news[i].look(world.state(), feet[i], static_cast<std::uint32_t>(tick));
            for (const auto& view : news[i].moves()) {
                const auto* hold = world.hold_of(view.card.body);
                moves += loose::LooseMoveWire::write(view, feet[i], hold != nullptr) ? 1U : 0U;
                held += hold != nullptr ? 1U : 0U;
            }
        }
        news_taken.push_back(milliseconds_since(wrote));
    }
    std::printf("%u people, %u things, %.0f awake, %d ticks of 33.3 ms, one thread\n", people,
                things, static_cast<double>(awake) / ticks, ticks);
    print("physics for a tick", physics_taken);
    print("news for all", news_taken);
    std::printf("%.1f kB/s for each person, %.0f %% of it held things\n",
                static_cast<double>(moves * sizeof(wire::LooseMove)) / ticks * 30.0 / people / 1000.0,
                100.0 * static_cast<double>(held) / static_cast<double>(std::max<std::size_t>(moves, 1)));
}
