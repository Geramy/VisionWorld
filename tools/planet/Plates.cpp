#include "Plates.hpp"

#include "Exact.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vw::planet_maker {

using globe::Vector;

Plates::Plates(const Dice& dice) : dice_(dice) {
    place_plates();
    place_shields();
    place_hot_spots();
}

void Plates::place_plates() {
    const auto count = 15 + static_cast<std::uint64_t>(dice_.part(1, 900) * 7.0);
    for (std::uint64_t i = 0; i < count; ++i) {
        // Not too close to the others, less strictly with every attempt.
        Vector middle;
        for (std::uint64_t attempt = 0; attempt < 40; ++attempt) {
            middle = dice_.direction(i * 41 + attempt, 901);
            auto room = 2.0;
            for (const auto& plate : plates_) {
                room = std::min(room, (plate.middle - middle).length());
            }
            if (room > 0.62 - 0.01 * static_cast<double>(attempt)) {
                break;
            }
        }
        plates_.push_back({middle, dice_.direction(i, 902) * mix(0.5, 1.2, dice_.part(i, 903)),
                           0.16 * dice_.part(i, 904)});
    }
}

void Plates::place_shields() {
    const auto continents = 5 + static_cast<std::uint64_t>(dice_.part(2, 900) * 4.0);
    std::vector<Vector> middles;
    for (std::uint64_t i = 0; i < continents; ++i) {
        Vector best;
        auto most_room = -9.0;
        for (std::uint64_t attempt = 0; attempt < 24; ++attempt) {
            const auto middle = dice_.direction(i * 31 + attempt, 910);
            auto room = std::min(1.0, 3.2 * (0.95 - std::abs(middle.y)));
            for (const auto& other : middles) {
                room = std::min(room, (middle - other).length());
            }
            if (room > most_room) {
                most_room = room;
                best = middle;
            }
        }
        middles.push_back(best);

        // Two large continents, two of middle size, and small ones.
        const auto chance = dice_.part(i, 911);
        const auto size = i < 2   ? mix(0.40, 0.50, chance)
                          : i < 4 ? mix(0.28, 0.38, chance)
                                  : mix(0.15, 0.26, chance);
        const auto way = best.cross(dice_.direction(i, 912)).normalized();
        const auto parts = 2 + static_cast<std::uint64_t>(dice_.part(i, 913) * 3.0);
        for (std::uint64_t part = 0; part < parts; ++part) {
            const auto radius = size * mix(0.55, 1.0, dice_.part(i * 7 + part, 914));
            shields_.push_back({best, radius});
            const auto turn = (way + dice_.direction(i * 9 + part, 915) * 0.9).normalized();
            best = (best + turn * (0.85 * radius)).normalized();
        }
    }
}

void Plates::place_hot_spots() {
    constexpr std::uint64_t kRows = 26;
    for (std::uint64_t row = 0; row < kRows; ++row) {
        auto at = dice_.direction(row, 930);
        auto own = std::size_t{0};
        auto closest = 99.0;
        for (std::size_t i = 0; i < plates_.size(); ++i) {
            const auto apart = at - plates_[i].middle;
            if (apart.dot(apart) < closest) {
                closest = apart.dot(apart);
                own = i;
            }
        }
        auto way = plates_[own].spin.cross(at);
        way = (way + dice_.direction(row, 931) * (0.3 * way.length())).normalized();
        const auto count = 7 + static_cast<std::uint64_t>(dice_.part(row, 932) * 8.0);
        const auto size = mix(0.6, 1.3, dice_.part(row, 933));
        for (std::uint64_t i = 0; i < count; ++i) {
            const auto age = static_cast<double>(i) / static_cast<double>(count);
            const auto number = row * 40 + i;
            hot_spots_.push_back({at, size * mix(0.019, 0.006, age) * mix(0.4, 1.35, dice_.part(number, 934)),
                                  mix(2100.0, 120.0, age) * mix(0.5, 1.0, dice_.part(number, 935))});
            at = (at + way * (0.030 * mix(0.35, 1.9, dice_.part(number, 936))) +
                  dice_.direction(number, 937) * 0.019)
                     .normalized();
            way = (way - at * way.dot(at) + dice_.direction(number, 938) * 0.22).normalized();
        }
    }
}

double Plates::crust(const Vector& direction, const Vector& bent) const {
    auto crust = -1.0;
    for (const auto& shield : shields_) {
        // Grows together smoothly where two overlap.
        const auto inland = (shield.radius - (bent - shield.middle).length()) / 0.26;
        const auto share = std::clamp(0.5 + 0.5 * (inland - crust) / 0.3, 0.0, 1.0);
        crust = mix(crust, inland, share) + 0.35 * share * (1.0 - share);
    }
    crust = std::min(crust, 0.9) + 1.45 * dice_.waves(direction * 2.7, 9, 0.56, 70);
    // Seas inside continents.
    return crust - 1.6 * step(0.26, 0.55, dice_.waves(direction * 3.4, 4, 0.5, 90)) * step(0.1, 0.8, crust);
}

Plates::Nearest Plates::nearest(const Vector& direction) const {
    Nearest nearest;
    for (std::size_t i = 0; i < plates_.size(); ++i) {
        const auto apart = direction - plates_[i].middle;
        const auto distance = apart.dot(apart) - plates_[i].size;
        if (distance < nearest.distance) {
            nearest = {i, distance};
        }
    }
    return nearest;
}

Plates::Lie Plates::lie(const Vector& direction) const {
    const auto bend = dice_.bend(direction * 1.7, 4, 0.5, 10);
    const auto fine = dice_.bend(direction * 9.0, 5, 0.55, 40);
    Lie lie;
    lie.crust = crust(direction, (direction + bend * 0.34 + fine * 0.035).normalized());

    const auto bent = (direction + bend * 0.2 + fine * 0.03).normalized();
    const auto [own, distance] = nearest(bent);
    const auto& here = plates_[own];
    const auto along = 1.0 + 0.75 * dice_.waves(direction * 4.5, 4, 0.5, 110);
    for (std::size_t i = 0; i < plates_.size(); ++i) {
        if (i == own) {
            continue;
        }
        const auto& there = plates_[i];
        const auto between = there.middle - here.middle;
        const auto gap = between.length();
        const auto apart = bent - there.middle;
        const auto to_border = (apart.dot(apart) - there.size - distance) / (2.0 * gap);
        if (to_border > 0.4) {
            continue;
        }
        const auto push = here.spin.cross(direction) - there.spin.cross(direction);
        const auto meet = push.dot(between) / gap * std::max(0.0, along);
        const auto near = to_border / 0.045;
        lie.belt = std::max(lie.belt, std::clamp(2.1 * meet, 0.0, 1.5) * bell(near));
        lie.high = std::max(lie.high, std::clamp(2.1 * meet, 0.0, 1.5) * bell(near / 3.0));
        lie.arc = std::max(lie.arc, std::clamp(1.8 * meet, 0.0, 1.3) * bell(to_border / 0.022));
        lie.rift = std::max(lie.rift, std::clamp(-1.5 * meet, 0.0, 1.2) * bell(to_border / 0.02));
    }
    return lie;
}

}  // namespace vw::planet_maker
