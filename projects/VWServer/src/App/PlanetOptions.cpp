#include <VWServer/App/PlanetOptions.hpp>

#include <VWNature/Planet/Places.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <cstddef>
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

}  // namespace

PlanetOptions PlanetOptions::from(const CommandLine& line, const char* usual) {
    const std::filesystem::path directory = line.text(kPlanet, usual);
    if (directory.empty()) {
        return {};
    }
    const auto plan = content_of(directory / "planet.plan");
    const auto places = nature::Places::read(content_of(directory / "places.txt"));
    return {nature::LandMaker{std::make_shared<const nature::PlanetGround>(std::as_bytes(std::span{plan}))},
            position_of(globe::Place::above(nature::Places::first_start(places).direction, 0.0))};
}

}  // namespace vw::server
