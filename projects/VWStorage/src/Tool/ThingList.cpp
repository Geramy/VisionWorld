#include <VWStorage/Tool/ThingList.hpp>

#include <VWShared/Things/Shape.hpp>
#include <VWShared/Things/ThingPlace.hpp>

#include <array>
#include <cstdint>
#include <cstdio>

namespace vw::storage {
namespace {

/// Like printf.
std::string printed(const char* format, auto... values) {
    std::array<char, 96> text{};
    const auto length = std::snprintf(text.data(), text.size(), format, values...);
    return {text.data(), static_cast<std::size_t>(length)};
}

}  // namespace

std::vector<std::string> ThingList::lines_about(PersonId person) {
    const auto known = connection_.run(
        "SELECT has_hidden_things FROM people WHERE person = $1", Parameters{person});
    if (known.size() == 0) {
        return {"There is nobody with this number"};
    }
    const auto rows = connection_.run(
        "SELECT thing, shape, color, size_x, size_y, size_z, cities.name, "
        "round(10000 * degrees(atan2(middle_y, sqrt(middle_x::float8 ^ 2 + middle_z::float8 ^ 2))))::bigint, "
        "round(10000 * degrees(atan2(middle_x, middle_z)))::bigint, "
        "things.x, things.y, things.z FROM things JOIN cities USING (city) WHERE owner = $1 "
        "ORDER BY city, thing",
        Parameters{person});
    std::vector<std::string> lines{std::to_string(rows.size()) + " things, " +
                                   (known.boolean(0, 0) ? "hidden" : "for everyone to see")};
    for (int i = 0; i < rows.size(); ++i) {
        const auto number = [&](int column, double per_unit) {
            return static_cast<double>(rows.integer(i, column)) / per_unit;
        };
        constexpr double kMillimetres = 1'000.0;
        constexpr double kPerDegree = 10'000.0;
        constexpr double kSteps = things::ThingPlace::kStepsPerMetre;
        const auto* shape = things::facts_of(static_cast<things::Shape>(rows.integer(i, 1)));
        lines.push_back(
            std::to_string(static_cast<std::uint64_t>(rows.id<ThingId>(i, 0))) + ": " +
            (shape == nullptr ? std::string{"thing"} : std::string{shape->name}) +
            printed(" #%06x, %.2f x %.2f x %.2f m", static_cast<unsigned>(rows.integer(i, 2)),
                    number(3, kMillimetres), number(4, kMillimetres), number(5, kMillimetres)) +
            ", in " + rows.text(i, 6) +
            printed(" (%.4f, %.4f) at %.0f, %.0f, %.0f m up", number(7, kPerDegree), number(8, kPerDegree),
                    number(9, kSteps), number(11, kSteps), number(10, kSteps)));
    }
    return lines;
}

}  // namespace vw::storage
