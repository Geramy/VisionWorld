#include <VWScripting/Runtime/ScriptEngine.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using Clock = std::chrono::steady_clock;
    using namespace vw;
    using namespace vw::scripting;

    const char* source = R"(
        local phase = 0
        function loop(dt)
            phase += dt
            if phase > 1.0 then
                phase -= 1.0
                object:applyImpulse(0, 0.1, 0)
            end
        end
    )";

    for (const std::size_t count : {std::size_t{1}, std::size_t{100}}) {
        ScriptHost host;
        host.apply_impulse = [](ThingId, ScriptVec3) { return true; };
        ScriptEngine engine{host};
        for (std::uint64_t i = 1; i <= count; ++i) {
            static_cast<void>(engine.load(ThingId{i}, PersonId{1}, source));
        }
        std::size_t bytes = 0;
        for (std::uint64_t i = 1; i <= count; ++i) {
            bytes += engine.find(ThingId{i})->memory_used();
        }
        std::vector<double> ms;
        ms.reserve(1800);
        for (int tick = 0; tick < 1800; ++tick) {
            const auto t0 = Clock::now();
            engine.step(1.0 / 30.0);
            const auto t1 = Clock::now();
            ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }
        std::ranges::sort(ms);
        std::cout << count << " scripts (1800 ticks): median " << ms[ms.size() / 2]
                  << " ms, 95% " << ms[ms.size() * 95 / 100]
                  << " ms, worst " << ms.back()
                  << " ms, VM RAM " << (static_cast<double>(bytes) / 1024.0) << " kB ("
                  << (static_cast<double>(bytes) / static_cast<double>(count) / 1024.0)
                  << " kB/script)\n";
    }
    return 0;
}
