#include <VWNature/Planet/Places.hpp>

#include <VWNature/Planet/Turns.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>

namespace vw::nature {
namespace {

constexpr std::array<std::pair<std::string_view, Places::Kind>, 7> kKinds{{
    {"start", Places::Kind::Start},
    {"continent", Places::Kind::Continent},
    {"sea", Places::Kind::Sea},
    {"mountains", Places::Kind::Mountains},
    {"region", Places::Kind::Region},
    {"islands", Places::Kind::Islands},
    {"river", Places::Kind::River},
}};

std::string_view take_until(std::string_view& text, char end) {
    const auto length = text.find(end);
    const auto part = text.substr(0, length);
    text.remove_prefix(length == std::string_view::npos ? text.size() : length + 1);
    return part;
}

/// Such as -12.5. Read here, as what the library reads can depend on the country.
std::optional<double> number(std::string_view text) {
    const auto is_negative = text.starts_with('-');
    text.remove_prefix(is_negative ? 1 : 0);
    auto digits = 0.0;
    auto parts = 1.0;
    auto is_behind_point = false;
    if (text.empty() || text.size() > 12) {
        return std::nullopt;
    }
    for (const auto sign : text) {
        if (sign == '.' && !is_behind_point) {
            is_behind_point = true;
        } else if (sign >= '0' && sign <= '9') {
            digits = digits * 10.0 + (sign - '0');
            parts *= is_behind_point ? 10.0 : 1.0;
        } else {
            return std::nullopt;
        }
    }
    return (is_negative ? -digits : digits) / parts;
}

std::optional<Places::Place> place(std::string_view line) {
    const auto kind = take_until(line, '\t');
    const auto name = take_until(line, '\t');
    const auto north = number(take_until(line, '\t'));
    const auto east = number(line);
    if (name.empty() || !north || !east || std::abs(*north) > 90.0 || std::abs(*east) > 180.0) {
        return std::nullopt;
    }
    for (const auto& [word, known] : kKinds) {
        if (word == kind) {
            return Places::Place{known, std::string{name}, Places::direction_at(*north, *east)};
        }
    }
    return std::nullopt;
}

}  // namespace

std::vector<Places::Place> Places::read(std::string_view text) {
    std::vector<Place> found;
    for (std::size_t number = 1; !text.empty(); ++number) {
        const auto line = take_until(text, '\n');
        if (line.empty() || line.starts_with('#')) {
            continue;
        }
        auto read = place(line);
        if (!read) {
            throw std::runtime_error("Line " + std::to_string(number) +
                                     " of the places on the planet cannot be read.");
        }
        found.push_back(std::move(*read));
    }
    return found;
}

const Places::Place& Places::first_start(const std::vector<Place>& places) {
    const auto start = std::ranges::find(places, Kind::Start, &Place::kind);
    if (start == places.end()) {
        throw std::runtime_error("There is no start among the places on the planet.");
    }
    return *start;
}

globe::Vector Places::direction_at(double degrees_north, double degrees_east) {
    const auto east = (degrees_east < 0.0 ? degrees_east + 360.0 : degrees_east) / 360.0;
    const auto from_pole = (90.0 - degrees_north) / 360.0;
    const auto wide = turns::sine(from_pole);
    return {wide * turns::sine(east), turns::cosine(from_pole), wide * turns::cosine(east)};
}

}  // namespace vw::nature
