#include <VWClientCore/Scene/SceneList.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <random>
#include <vector>

namespace {

std::atomic<std::size_t> taken{0};

}  // namespace

// Counts how often memory is taken from the system.
void* operator new(std::size_t size) {
    ++taken;
    if (void* memory = std::malloc(size)) {
        return memory;
    }
    throw std::bad_alloc{};
}
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

namespace vw::client {
namespace {

constexpr std::size_t kPerCell = 50;
constexpr float kCellMetres = 32.0F;

SceneView::Matrix eye(float angle, float right, const avatar::Vector3& viewer) {
    const auto across = std::cos(angle);
    const auto ahead = std::sin(angle);
    return {across, 0, 0, ahead, 0, 1, 0, 0, ahead, 0, 0, -across,
            -right - ahead * viewer.z, -viewer.y, 0.1F, across * viewer.z};
}

/// Balls and boxes of 0.6 to 2 m on a square of land, with the player in the middle.
void fill(SceneList& list, std::size_t things) {
    const auto ball = list.models().add(
        {.state = 0, .levels = 3, .triangle_areas = {3.14F / 960, 3.14F / 240, 3.14F / 60}});
    const auto box = list.models().add({.state = 1});
    std::mt19937 random{1};
    const auto share = [&] { return static_cast<float>(random() % 4'096) / 4'096.0F; };
    const auto cells = things / kPerCell;
    const auto per_side = static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(cells))));
    for (std::size_t cell = 0; cell < cells; ++cell) {
        const auto from_middle = [&](std::size_t number) {
            return (static_cast<float>(number) - static_cast<float>(per_side) / 2.0F) * kCellMetres;
        };
        std::vector<SceneThing> in_cell;
        for (std::size_t i = 0; i < kPerCell; ++i) {
            const auto size = 0.6F + 1.4F * share();
            in_cell.push_back({.model = i % 2 == 0 ? ball : box,
                               .place = {share() * kCellMetres, share(), share() * kCellMetres},
                               .turn = {},
                               .size = {size, size, size}});
        }
        const auto number = list.add();
        list.place(number, {.place = {from_middle(cell % per_side), 0, from_middle(cell / per_side)}, .turn = {}});
        list.fill(number, in_cell);
    }
}

enum class Stand { InTheMiddle, OutsideLookingIn };

/// In the middle they turn around once in so many pictures.
void measure(std::size_t things, Stand stand) {
    constexpr std::size_t kPictures = 2'000;
    SceneList list{things};
    fill(list, things);
    const auto side = std::sqrt(static_cast<float>(things / kPerCell)) * kCellMetres;
    const avatar::Vector3 viewer{0, 1.7F, stand == Stand::InTheMiddle ? 0.0F : side};
    std::vector<SceneInstance> out(things);
    std::vector<double> times;
    times.reserve(kPictures);
    std::size_t seen = 0;
    std::size_t groups = 0;
    std::size_t before = 0;
    for (std::size_t picture = 0; picture < kPictures; ++picture) {
        if (picture == 1) {
            before = taken;
        }
        const auto turned = stand == Stand::InTheMiddle ? 6.283F : 0.1F;
        const auto angle = turned * static_cast<float>(picture) / static_cast<float>(kPictures);
        const std::array eyes{eye(angle, -0.03F, viewer), eye(angle, 0.03F, viewer)};
        const auto start = std::chrono::steady_clock::now();
        list.look({viewer, eyes, 1'950.0F});
        list.write(out);
        times.push_back(std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start)
                            .count());
        seen += list.count();
        groups += list.groups().size();
    }
    const auto memory = taken - before;
    std::ranges::sort(times);
    std::printf("%6zu things, %5zu in view, %2zu groups: %7.1f us, 95 %%: %7.1f us, worst: %7.1f us, "
                "memory taken %zu times\n",
                things, seen / kPictures, groups / kPictures, times[kPictures / 2],
                times[kPictures * 95 / 100], times.back(), memory);
}

}  // namespace
}  // namespace vw::client

int main() {
    for (const std::size_t things : {100U, 1'000U, 10'000U, 100'000U}) {
        vw::client::measure(things, vw::client::Stand::InTheMiddle);
        vw::client::measure(things, vw::client::Stand::OutsideLookingIn);
    }
    return 0;
}
