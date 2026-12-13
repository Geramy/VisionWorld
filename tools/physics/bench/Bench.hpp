#pragma once

#include "IBenchEngine.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <numeric>
#include <string>
#include <vector>

namespace vw::bench {

/// Plays scenes and prints one line of comma separated values for each:
///   engine,settings,scene,bodies,median ms,p99 ms,worst ms,awake,below ground,
///   farthest moved m,off the exact way m,fingerprint,stages
template <BenchEngine Engine>
class Bench {
public:
    static void play(const Scene& scene) {
        auto engine = std::make_unique<Engine>(scene);
        std::vector<double> times;
        static_cast<void>(engine->stages());
        const auto rate = steps_a_second();
        const auto steps = scene.steps * rate / 60;
        for (int step = 0; step < steps; ++step) {
            for (std::size_t i = 0; i < scene.bodies.size(); ++i) {
                if (scene.bodies[i].is_person) {
                    engine->lead(i, person_at(scene.bodies[i], static_cast<double>(step + 1) / rate));
                }
            }
            const auto began = Clock::now();
            engine->step();
            times.push_back(
                std::chrono::duration<double, std::milli>(Clock::now() - began).count());
        }
        auto stages = engine->stages();
        const auto all = std::accumulate(times.begin(), times.end(), 0.0);
        stages += "a second of world " + std::to_string(all * rate / steps) + ";";
        std::ranges::sort(times);

        int below = 0;
        double farthest = 0.0;
        std::uint64_t print = 0xCBF2'9CE4'8422'2325;
        for (std::size_t i = 0; i < scene.bodies.size(); ++i) {
            const auto place = engine->place(i);
            below += place.height() < Scene::height(place.up(), scene.is_level) ? 1 : 0;
            const auto moved = (place - scene.bodies[i].place).length();
            farthest = scene.has_to_stand ? std::max(farthest, moved) : 0.0;
            for (const auto part : {place.x, place.y, place.z}) {
                print = (print ^ static_cast<std::uint64_t>(part)) * 0x100'0000'01B3;
            }
        }
        std::printf("%s,%s,%s,%zu,%.4f,%.4f,%.4f,%zu,%d,%.4f,%.4f,%016llx,%s\n", Engine::kName,
                    Engine::settings().c_str(), scene.name.c_str(), scene.bodies.size(),
                    times[times.size() / 2], times[times.size() * 99 / 100], times.back(),
                    engine->awake(), below, farthest, missed(scene, engine->place(0)),
                    static_cast<unsigned long long>(print), stages.c_str());
        std::fflush(stdout);
    }

    /// All scenes, or those named. fall, calm or rest (calm, but put in asleep) followed by a
    /// number makes one with so many things.
    static int main(int argc, char** argv) {
        for (int i = 1; i < argc; ++i) {
            const std::string name = argv[i];
            const int count = name.starts_with("fall") ? std::atoi(name.c_str() + 4) : 0;
            if (count > 0 && count != 200 && count != 2000) {
                play(Scene::falling(count));
            }
            const bool is_stored = name.starts_with("rest");
            const int calm =
                is_stored || name.starts_with("calm") ? std::atoi(name.c_str() + 4) : 0;
            if (calm > 0) {
                play(Scene::calm(calm, is_stored));
            }
        }
        for (const auto& scene : Scene::all()) {
            const bool is_wanted =
                argc < 2 || std::any_of(argv + 1, argv + argc, [&scene](const char* name) {
                    return scene.name == name;
                });
            if (is_wanted) {
                play(scene);
            }
        }
        return 0;
    }

private:
    using Clock = std::chrono::steady_clock;

    /// How far from the exact way the thrown ball ended, worked out in tiny double steps.
    [[nodiscard]] static double missed(const Scene& scene, const globe::Place& end) {
        if (scene.name != "thrown") {
            return 0.0;
        }
        constexpr int kParts = 100;
        const double part = 1.0 / steps_a_second() / kParts;
        auto place = scene.bodies[0].place.from_centre();
        auto speed = scene.bodies[0].speed;
        for (int i = 0; i < scene.steps * steps_a_second() / 60 * kParts; ++i) {
            const auto half = speed + globe::Ball::gravity_at(place) * (0.5 * part);
            place = place + half * part;
            speed = half + globe::Ball::gravity_at(place) * (0.5 * part);
        }
        return (end.from_centre() - place).length();
    }
};

}  // namespace vw::bench
