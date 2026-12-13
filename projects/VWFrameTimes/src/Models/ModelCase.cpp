#include <VWFrameTimes/Models/ModelCase.hpp>

#include <array>
#include <format>

namespace vw::frame_times {
namespace {

using Shape = SampleModel::Shape;
using Solidity = scan::ModelPack::Solidity;
using Where = ModelCase::Where;

std::size_t versions_of(std::size_t triangles) {
    constexpr std::size_t kFewest = 200;
    std::size_t versions = 1;
    while (versions < 6 && (triangles /= 4) >= kFewest) {
        ++versions;
    }
    return versions;
}

void add_triangles(std::vector<ModelCase>& cases) {
    constexpr std::array<std::size_t, 6> kTriangles{1'000, 10'000, 50'000, 100'000, 300'000, 1'000'000};
    for (const auto triangles : kTriangles) {
        cases.push_back({"one near", std::format("{} triangles", triangles), {.triangles = triangles}, Where::Near});
    }
    for (const std::size_t things : {20U, 200U}) {
        for (const auto triangles : kTriangles) {
            const SampleModel::Wishes plain{.triangles = triangles};
            auto versions = plain;
            versions.versions = versions_of(triangles);
            if (things * triangles <= 60'000'000) {
                cases.push_back({std::format("{} things with one version", things), std::format("{} triangles", triangles), plain, Where::Rows, things});
            }
            cases.push_back({std::format("{} things with all versions", things), std::format("{} triangles", triangles), versions, Where::Rows, things});
        }
    }
    cases.push_back({"100 chairs", "one version", {.triangles = 20'000}, Where::Rows, 100});
    cases.push_back({"100 chairs", "all versions", {.triangles = 20'000, .versions = 4}, Where::Rows, 100});
}

void add_squares(std::vector<ModelCase>& cases) {
    for (const std::size_t triangles : {10'000U, 100'000U}) {
        for (const std::size_t things : {100U, 300U, 1'000U, 3'000U}) {
            cases.push_back({"square of 32 m", std::format("{} things of {}", things, triangles),
                             {.triangles = triangles, .versions = versions_of(triangles)}, Where::Square, things});
        }
    }
    for (const std::size_t things : {100U, 300U}) {
        cases.push_back({"square of 32 m", std::format("{} different things of 10000", things),
                         {.triangles = 10'000, .versions = 3}, Where::Square, things, things});
    }
}

void add_corners(std::vector<ModelCase>& cases) {
    using Corners = SampleModel::Corners;
    for (const std::size_t triangles : {100'000U, 300'000U, 1'000'000U}) {
        cases.push_back({"corners", std::format("{} ordered", triangles), {.triangles = triangles}, Where::Near});
        cases.push_back({"corners", std::format("{} as made", triangles), {.triangles = triangles, .corners = Corners::AsMade}, Where::Near});
        cases.push_back({"corners", std::format("{} not shared", triangles), {.triangles = triangles, .corners = Corners::NotShared}, Where::Near});
    }
}

void add_sizes(std::vector<ModelCase>& cases) {
    // As many as two eyes of 1888 x 1792 pixels have each.
    constexpr std::size_t kPixels = 1888 * 1792;
    for (const std::size_t pixels : {3'000U, 200U, 50U, 16U, 8U, 4U, 2U, 1U}) {
        cases.push_back({"size of triangles", std::format("{} pixels each", pixels),
                         {.shape = Shape::Sheet, .triangles = kPixels / pixels}});
    }
}

void add_layers(std::vector<ModelCase>& cases) {
    const auto add = [&](const char* name, Solidity solidity, std::size_t layers) {
        cases.push_back({"layers", std::format("{} {}", layers, name),
                         {.shape = Shape::Sheet, .triangles = 200, .pages = 1, .solidity = solidity, .layers = layers}});
    };
    for (const std::size_t layers : {1U, 2U, 4U, 8U}) {
        add("solid", Solidity::kSolid, layers);
        add("cut out", Solidity::kCut, layers);
        add("see-through", Solidity::kSeeThrough, layers);
    }
}

void add_looks(std::vector<ModelCase>& cases) {
    for (const std::size_t materials : {1U, 4U, 16U, 64U, 256U}) {
        cases.push_back({"materials", std::format("{} materials", materials),
                         {.shape = Shape::Sheet, .triangles = 10'000, .materials = materials}});
    }
    for (const bool has_slopes : {false, true}) {
        for (const std::size_t side : {1024U, 2048U}) {
            for (const std::size_t pages : {1U, 4U, 8U, 16U, 32U}) {
                cases.push_back({"pages", std::format("{} of {}{}", pages, side, has_slopes ? " with slopes" : ""),
                                 {.shape = Shape::Sheet, .triangles = 10'000, .materials = 36, .pages = pages, .has_slopes = has_slopes},
                                 Where::WholeView, 1, 1, side});
            }
        }
    }
    cases.push_back({"pages", "none", {.shape = Shape::Sheet, .triangles = 10'000, .materials = 36}});
}

void add_draws(std::vector<ModelCase>& cases) {
    constexpr std::size_t kThings = 256;
    for (const std::size_t models : {1U, 4U, 16U, 64U, 256U}) {
        cases.push_back({"different models", std::format("{} models", models), {.triangles = 1'000}, Where::Rows, kThings, models});
    }
}

}  // namespace

std::vector<ModelCase> ModelCase::all() {
    std::vector<ModelCase> cases;
    add_triangles(cases);
    add_squares(cases);
    add_corners(cases);
    add_sizes(cases);
    add_layers(cases);
    add_looks(cases);
    add_draws(cases);
    return cases;
}

}  // namespace vw::frame_times
