// vw_land_heights SEED X Z METRES SAMPLES: heights above the sea, warmth and moisture from 0
// to 1, and the level of the water there, 0 for the sea, of a square around (X, Z) as rows
// of floats, to the standard output. Places are metres from the start, z grows to the south.

#include <VWServer/Nature/AreaLibrary.hpp>
#include <VWServer/Nature/LandSquare.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

int main(int count, char** arguments) {
    using namespace vw::server;
    if (count != 6) {
        std::fputs("vw_land_heights SEED X Z METRES SAMPLES\n", stderr);
        return 1;
    }
    AreaLibrary library{std::stoull(arguments[1])};
    const auto metres = std::stod(arguments[4]);
    const auto west = std::stod(arguments[2]) - metres / 2.0;
    const auto north = std::stod(arguments[3]) - metres / 2.0;
    const auto samples = std::stoul(arguments[5]);

    // Small squares, as only so many areas are kept at once.
    constexpr std::size_t kSide = 64;
    const auto step = metres / static_cast<double>(samples);
    const auto squares = (samples + kSide - 1) / kSide;
    std::vector<std::array<float, 4>> found(samples * samples);
    for (std::size_t square = 0; square < squares * squares; ++square) {
        const auto first_x = square % squares * kSide;
        const auto first_z = square / squares * kSide;
        LandSquare land{west + static_cast<double>(first_x) * step,
                        north + static_cast<double>(first_z) * step, kSide * step};
        land.take_areas(library);
        for (auto row = first_z; row < std::min(samples, first_z + kSide); ++row) {
            for (auto column = first_x; column < std::min(samples, first_x + kSide); ++column) {
                const auto x = west + static_cast<double>(column) * step;
                const auto z = north + static_cast<double>(row) * step;
                found[row * samples + column] = {
                    static_cast<float>(land.height(x, z)),
                    static_cast<float>(library.plan().warmth(x, z)),
                    static_cast<float>(library.plan().moisture(x, z)),
                    static_cast<float>(land.water(x, z, step, 0.0).value_or(0.0))};
            }
        }
    }
    const auto written = std::fwrite(found.data(), sizeof(found.front()), found.size(), stdout);
    return written == found.size() ? 0 : 1;
}
