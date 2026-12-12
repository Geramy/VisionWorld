#pragma once

#include <array>
#include <cstddef>

namespace vw::client {

/// Which version of a person is drawn: 0 is the finest. The distances are those of
/// "budgets" in tools/avatar/skeleton.json, for a person of life size; a giant is as
/// fine from further away.
class DetailLevel {
public:
    using Number = std::size_t;

    /// `rank` is how many others are nearer. Only so many may be drawn finely, however
    /// close a crowd comes.
    static Number at(float metres_away, std::size_t rank);

    /// The same for someone who was at `last`. They keep it until they are clearly
    /// nearer or further, so that nobody flickers between two.
    static Number next(Number last, float metres_away, std::size_t rank);

private:
    struct Band {
        float up_to_metres;
        std::size_t most_people;
    };
    static constexpr std::array kBands{Band{4.0F, 10}, Band{12.0F, 50}, Band{40.0F, 256}};
};

}  // namespace vw::client
