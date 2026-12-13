#include <VWServer/App/PlanetOptions.hpp>

#include <VWNature/Planet/Places.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>

namespace vw::server {
namespace {

std::string content_of(const std::filesystem::path& path) {
    std::ifstream file{path, std::ios::binary};
    std::string content{std::istreambuf_iterator<char>{file}, {}};
    if (!file || content.empty()) {
        throw std::runtime_error("Cannot read " + path.string());
    }
    return content;
}

PlanetOptions on_planet(const std::filesystem::path& directory) {
    if (directory.empty()) {
        return {};
    }
    const auto plan = content_of(directory / "planet.plan");
    const auto places = nature::Places::read(content_of(directory / "places.txt"));
    return {nature::LandMaker{std::make_shared<const nature::PlanetGround>(std::as_bytes(std::span{plan}))},
            position_of(globe::Place::above(nature::Places::first_start(places).direction, 0.0))};
}

}  // namespace

PlanetOptions PlanetOptions::from(const CommandLine& line, const char* usual) {
    auto options = on_planet(line.text(kPlanet, usual));
    const auto east = line.number<std::uint16_t>(kArriveEast, 0);
    if (east > kFarthestArrival) {
        throw std::invalid_argument("--arrive-east is at most 10000 metres");
    }
    if (east > 0) {
        options.arrival = moved_by(options.start, {static_cast<float>(east), 0.0F, 0.0F});
    }
    return options;
}

}  // namespace vw::server
