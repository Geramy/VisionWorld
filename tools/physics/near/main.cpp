#include <VWClientCore/Timing/NearPhysics.hpp>

#include <cstdio>
#include <string_view>

/// The physics near one player, as the app measures it with -MeasurePhysics YES.
int main(int argc, char** argv) {
    const bool in_real_time = argc > 1 && std::string_view{argv[1]} == "--real-time";
    for (const std::uint32_t things : {1U, 50U, 300U}) {
        std::puts(vw::client::NearPhysics::measure(things, 1800, in_real_time).line().c_str());
        std::fflush(stdout);
    }
}
