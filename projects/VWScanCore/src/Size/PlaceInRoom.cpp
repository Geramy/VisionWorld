#include <VWScanCore/Size/PlaceInRoom.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <random>
#include <vector>

namespace vw::scan {
namespace {

using avatar::Rotation;
using avatar::Vector3;

constexpr std::size_t kFewestCameras = 6;
/// Cameras this many times worse than the usual one are left out.
constexpr float kFarOff = 3.0F;
/// Metres. Closer than this, differences come from rounding.
constexpr float kExact = 1e-4F;
/// As a share of how far the cameras are from each other.
constexpr double kMostError = 0.1;
/// Enough to meet three right cameras almost surely when a third of them is wrong.
constexpr int kAttempts = 200;

using Matrix4 = std::array<std::array<double, 4>, 4>;

struct Spread {
    Vector3 middle_in_model;
    Vector3 middle_in_room;
    double in_model = 0.0;
    double in_room = 0.0;
};

double square(const Vector3& v) {
    return static_cast<double>(v.x) * static_cast<double>(v.x) + static_cast<double>(v.y) * static_cast<double>(v.y) +
           static_cast<double>(v.z) * static_cast<double>(v.z);
}

Spread measure(std::span<const KnownCamera> cameras) {
    Spread spread;
    const float share = 1.0F / static_cast<float>(cameras.size());
    for (const KnownCamera& camera : cameras) {
        spread.middle_in_model = spread.middle_in_model + camera.in_model * share;
        spread.middle_in_room = spread.middle_in_room + camera.in_room * share;
    }
    for (const KnownCamera& camera : cameras) {
        spread.in_model += square(camera.in_model - spread.middle_in_model);
        spread.in_room += square(camera.in_room - spread.middle_in_room);
    }
    return spread;
}

/// Horn 1987, "Closed-form solution of absolute orientation using unit quaternions": the best
/// turn is the eigenvector of this matrix with the largest eigenvalue.
Matrix4 horn_matrix(std::span<const KnownCamera> cameras, const Spread& spread) {
    std::array<std::array<double, 3>, 3> s{};
    for (const KnownCamera& camera : cameras) {
        const Vector3 a = camera.in_model - spread.middle_in_model;
        const Vector3 b = camera.in_room - spread.middle_in_room;
        const std::array<double, 3> from{static_cast<double>(a.x), static_cast<double>(a.y), static_cast<double>(a.z)};
        const std::array<double, 3> to{static_cast<double>(b.x), static_cast<double>(b.y), static_cast<double>(b.z)};
        for (std::size_t i = 0; i < 3; ++i) {
            for (std::size_t j = 0; j < 3; ++j) {
                s[i][j] += from[i] * to[j];
            }
        }
    }
    return {{{s[0][0] + s[1][1] + s[2][2], s[1][2] - s[2][1], s[2][0] - s[0][2], s[0][1] - s[1][0]},
             {s[1][2] - s[2][1], s[0][0] - s[1][1] - s[2][2], s[0][1] + s[1][0], s[2][0] + s[0][2]},
             {s[2][0] - s[0][2], s[0][1] + s[1][0], s[1][1] - s[0][0] - s[2][2], s[1][2] + s[2][1]},
             {s[0][1] - s[1][0], s[2][0] + s[0][2], s[1][2] + s[2][1], s[2][2] - s[0][0] - s[1][1]}}};
}

/// Squares the matrix again and again, until only the strongest direction is left.
Rotation strongest_turn(Matrix4 m) {
    double largest = 0.0;
    for (const auto& row : m) {
        double sum = 0.0;
        for (const double value : row) {
            sum += std::abs(value);
        }
        largest = std::max(largest, sum);
    }
    for (std::size_t i = 0; i < 4; ++i) {
        m[i][i] += largest;
    }
    for (int step = 0; step < 30; ++step) {
        Matrix4 twice{};
        double size = 0.0;
        for (std::size_t i = 0; i < 4; ++i) {
            for (std::size_t j = 0; j < 4; ++j) {
                for (std::size_t k = 0; k < 4; ++k) {
                    twice[i][j] += m[i][k] * m[k][j];
                }
                size = std::max(size, std::abs(twice[i][j]));
            }
        }
        for (auto& row : twice) {
            for (double& value : row) {
                value /= size;
            }
        }
        m = twice;
    }
    const auto best = std::ranges::max_element(m, {}, [](const std::array<double, 4>& row) {
        return row[0] * row[0] + row[1] * row[1] + row[2] * row[2] + row[3] * row[3];
    });
    const double length = std::sqrt((*best)[0] * (*best)[0] + (*best)[1] * (*best)[1] + (*best)[2] * (*best)[2] + (*best)[3] * (*best)[3]);
    const auto part = [&](std::size_t i) { return static_cast<float>((*best)[i] / length); };
    return {part(1), part(2), part(3), part(0)};
}

PlaceInRoom fit(std::span<const KnownCamera> cameras, const Spread& spread) {
    PlaceInRoom place;
    place.turn = strongest_turn(horn_matrix(cameras, spread));
    place.metres_per_unit = static_cast<float>(std::sqrt(spread.in_room / spread.in_model));
    place.position = spread.middle_in_room - place.turn.turn(spread.middle_in_model) * place.metres_per_unit;
    return place;
}

float error(const PlaceInRoom& place, const KnownCamera& camera) {
    return static_cast<float>(std::sqrt(square(place.to_room(camera.in_model) - camera.in_room)));
}

float usual_error(const PlaceInRoom& place, std::span<const KnownCamera> cameras) {
    std::vector<float> errors;
    for (const KnownCamera& camera : cameras) {
        errors.push_back(error(place, camera));
    }
    const auto half = errors.begin() + static_cast<std::ptrdiff_t>(errors.size() / 2);
    std::nth_element(errors.begin(), half, errors.end());
    return *half;
}

/// The fit to three cameras that the others agree with most. Wrong cameras spoil a fit to all
/// of them so much that they cannot be told from the right ones afterwards.
std::optional<PlaceInRoom> best_of_three(std::span<const KnownCamera> cameras) {
    if (cameras.size() < kFewestCameras) {
        return std::nullopt;
    }
    // Always the same numbers, so that the same pictures always give the same model.
    std::minstd_rand random{1};
    std::optional<PlaceInRoom> best;
    for (int attempt = 0; attempt < kAttempts; ++attempt) {
        std::array<KnownCamera, 3> three;
        std::ranges::sample(cameras, three.begin(), 3, random);
        const Spread spread = measure(three);
        if (!(spread.in_model > 0.0) || !(spread.in_room > 0.0)) {
            continue;
        }
        PlaceInRoom place = fit(three, spread);
        place.usual_error = usual_error(place, cameras);
        if (!best || place.usual_error < best->usual_error) {
            best = place;
        }
    }
    return best;
}

}  // namespace

std::optional<PlaceInRoom> find_place(std::span<const KnownCamera> cameras) {
    const std::optional<PlaceInRoom> first = best_of_three(cameras);
    if (!first) {
        return std::nullopt;
    }
    const float most = std::max(first->usual_error * kFarOff, kExact);
    std::vector<KnownCamera> kept;
    std::ranges::copy_if(cameras, std::back_inserter(kept),
                         [&](const KnownCamera& camera) { return error(*first, camera) <= most; });
    if (kept.size() < kFewestCameras || kept.size() * 2 < cameras.size()) {
        return std::nullopt;
    }
    const Spread spread = measure(kept);
    PlaceInRoom place = fit(kept, spread);
    place.usual_error = usual_error(place, kept);
    const double apart = std::sqrt(spread.in_room / static_cast<double>(kept.size()));
    if (!(static_cast<double>(place.usual_error) < kMostError * apart)) {
        return std::nullopt;
    }
    return place;
}

}  // namespace vw::scan
