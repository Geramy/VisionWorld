#include "Scene.hpp"

#include <cmath>

namespace vw::bench {
namespace {

const globe::Vector kUp{0.36, 0.48, 0.8};
const globe::Vector kEast = globe::Vector{0.0, 1.0, 0.0}.cross(kUp).normalized();
const globe::Vector kNorth = kUp.cross(kEast);

/// Xorshift, the same on every machine.
class Random {
public:
    [[nodiscard]] double between(double low, double high) {
        state_ ^= state_ << 13U;
        state_ ^= state_ >> 7U;
        state_ ^= state_ << 17U;
        return low + (high - low) * static_cast<double>(state_ >> 11U) * 0x1p-53;
    }

private:
    std::uint64_t state_ = 0x9E37'79B9'7F4A'7C15;
};

[[nodiscard]] double lattice(double x, double z) {
    auto hash = static_cast<std::uint64_t>(static_cast<std::int64_t>(x)) * 0x9E37'79B9'7F4A'7C15 ^
                static_cast<std::uint64_t>(static_cast<std::int64_t>(z)) * 0xC2B2'AE3D'27D4'EB4F;
    hash ^= hash >> 31U;
    hash *= 0xBF58'476D'1CE4'E5B9;
    hash ^= hash >> 29U;
    return static_cast<double>(hash >> 11U) * 0x1p-53;
}

[[nodiscard]] double noise(double x, double z) {
    const auto left = std::floor(x);
    const auto near = std::floor(z);
    const auto u = x - left;
    const auto v = z - near;
    const auto a = u * u * (3.0 - 2.0 * u);
    const auto b = v * v * (3.0 - 2.0 * v);
    return (lattice(left, near) * (1.0 - a) + lattice(left + 1.0, near) * a) * (1.0 - b) +
           (lattice(left, near + 1.0) * (1.0 - a) + lattice(left + 1.0, near + 1.0) * a) * b;
}

[[nodiscard]] globe::Place at(double east, double north, double above, bool is_level) {
    const auto direction =
        (kUp * globe::Ball::kRadiusMetres + kEast * east + kNorth * north).normalized();
    return globe::Place::above(direction, Scene::height(direction, is_level) + above);
}

/// Upright where it stands, with the sides to the east and north.
[[nodiscard]] Quaternion upright(const globe::Place& place) {
    const auto y = place.up();
    const auto x = (kEast - y * kEast.dot(y)).normalized();
    const auto z = x.cross(y);
    // Out of the three axes. Nothing here is turned far enough for w to come near 0.
    const auto w = 0.5 * std::sqrt(1.0 + x.x + y.y + z.z);
    const auto part = 0.25 / w;
    return {static_cast<float>((y.z - z.y) * part), static_cast<float>((z.x - x.z) * part),
            static_cast<float>((x.y - y.x) * part), static_cast<float>(w)};
}

[[nodiscard]] SceneBody box(double half, double east, double north, double above, bool is_level) {
    SceneBody body;
    body.size[0] = body.size[1] = body.size[2] = static_cast<float>(half);
    body.place = at(east, north, above, is_level);
    body.turn = upright(body.place);
    return body;
}

}  // namespace

double Scene::height(const globe::Vector& direction, bool is_level) {
    if (is_level) {
        return 0.0;
    }
    const auto on_plane = direction * (globe::Ball::kRadiusMetres / direction.dot(kUp));
    const auto x = on_plane.dot(kEast);
    const auto z = on_plane.dot(kNorth);
    return 12.0 * noise(x / 40.0 + 100.0, z / 40.0 + 100.0) +
           2.5 * noise(x / 11.0 + 50.0, z / 11.0 + 50.0) + 0.3 * noise(x / 3.0, z / 3.0);
}

Scene Scene::still() {
    Scene scene{.name = "still1000", .bodies = {}, .steps = 600, .is_level = true};
    for (int i = 0; i < 1000; ++i) {
        scene.bodies.push_back(box(0.25, 1.5 * (i % 40 - 20), 1.5 * (i / 40 - 12), 0.25, true));
    }
    return scene;
}

Scene Scene::falling(int count) {
    Scene scene{.name = "fall" + std::to_string(count), .bodies = {}};
    Random random;
    const auto side = static_cast<int>(std::ceil(std::sqrt(count / 4.0)));
    for (int i = 0; i < count; ++i) {
        const auto layer = i / (side * side);
        const auto cell = i % (side * side);
        const auto east = (cell % side - side / 2) * 2.0 + random.between(-0.3, 0.3);
        const auto north = (cell / side - side / 2) * 2.0 + random.between(-0.3, 0.3);
        auto body = box(0.5, east, north, 3.0 + 2.5 * layer, false);
        body.form = static_cast<Form>(i % 3);
        for (auto& size : body.size) {
            size = static_cast<float>(random.between(0.1, 0.5));
        }
        body.density = static_cast<float>(random.between(200.0, 2000.0));
        scene.bodies.push_back(body);
    }
    return scene;
}

/// As a place where people live: nearly everything lies still, some walk and some falls.
Scene Scene::calm(int count, bool is_stored) {
    constexpr int kWalking = 100;
    constexpr int kFalling = 200;
    const std::string kind = is_stored ? "rest" : "calm";
    Scene scene{.name = kind + std::to_string(count), .bodies = {}, .steps = 1200,
                .is_level = true};
    const auto side = static_cast<int>(std::ceil(std::sqrt(count / 2.0)));
    const auto reach = 1.5 * side / 2.0 - 10.0;
    for (int i = 0; i < count; ++i) {
        // Two on top of each other.
        const auto cell = i / 2;
        scene.bodies.push_back(box(0.25, 1.5 * (cell % side - side / 2),
                                   1.5 * (cell / side - side / 2), 0.25 + 0.5 * (i % 2), true));
        scene.bodies.back().is_at_rest = is_stored;
    }
    Random random;
    for (int i = 0; i < kWalking; ++i) {
        auto body = box(0.0, random.between(-reach, reach), random.between(-reach, reach), 0.95,
                        true);
        body.form = Form::Capsule;
        body.size[0] = 0.3F;
        body.size[1] = 0.6F;
        body.is_person = true;
        scene.bodies.push_back(body);
    }
    // So high that the last of them lands at the end.
    for (int i = 0; i < kFalling; ++i) {
        auto body = box(0.2, random.between(-reach, reach), random.between(-reach, reach),
                        5.0 + 9.0 * i, true);
        body.form = static_cast<Form>(i % 3);
        scene.bodies.push_back(body);
    }
    return scene;
}

Scene Scene::pyramids() {
    Scene scene{.name = "pyramids", .bodies = {}, .steps = 1200, .is_level = true,
                .has_to_stand = true};
    for (int pyramid = 0; pyramid < 10; ++pyramid) {
        for (int row = 0; row < 10; ++row) {
            for (int i = 0; i < 10 - row; ++i) {
                scene.bodies.push_back(box(0.5, (i + row * 0.5 - 5.0) * 1.02, (pyramid - 5) * 4.0,
                                           0.5 + row, true));
            }
        }
    }
    return scene;
}

Scene Scene::towers() {
    Scene scene{.name = "towers", .bodies = {}, .steps = 1200, .is_level = true,
                .has_to_stand = true};
    for (int tower = 0; tower < 5; ++tower) {
        for (int i = 0; i < 15; ++i) {
            scene.bodies.push_back(box(0.25, 0.0, (tower - 2) * 5.0, 0.25 + 0.5 * i, true));
        }
    }
    return scene;
}

Scene Scene::people(int count) {
    Scene scene{.name = "people" + std::to_string(count), .bodies = {}, .steps = 1200,
                .is_level = true};
    Random random;
    for (int i = 0; i < 300; ++i) {
        scene.bodies.push_back(
            box(0.3, random.between(-40.0, 40.0), random.between(-40.0, 40.0), 0.3, true));
    }
    for (int i = 0; i < count; ++i) {
        auto body =
            box(0.0, random.between(-35.0, 35.0), random.between(-35.0, 35.0), 0.95, true);
        body.form = Form::Capsule;
        body.size[0] = 0.3F;
        body.size[1] = 0.6F;
        body.is_person = true;
        scene.bodies.push_back(body);
    }
    return scene;
}

Scene Scene::thrown() {
    Scene scene{.name = "thrown", .bodies = {}, .steps = 1200, .is_level = true};
    auto body = box(0.1, 0.0, 0.0, 50.0, true);
    body.form = Form::Ball;
    body.density = 1000.0F;
    body.speed = kEast * 300.0 + kUp * 300.0;
    scene.bodies.push_back(body);
    return scene;
}

std::vector<Scene> Scene::all() {
    return {still(), falling(200), falling(2000), pyramids(), towers(), people(100), thrown()};
}

globe::Place person_at(const SceneBody& person, double seconds) {
    // A circle out of two arcs of a parabola is round enough and needs no sine.
    constexpr double kRadius = 5.0;
    constexpr double kAroundPerSecond = 1.4 / (2.0 * 3.14159 * kRadius);
    const auto turns = seconds * kAroundPerSecond;
    const auto wave = [](double part) {
        const auto half = 2.0 * (part - std::floor(part));
        const auto k = half < 1.0 ? half : half - 1.0;
        return (half < 1.0 ? 4.0 : -4.0) * k * (1.0 - k);
    };
    return person.place.moved(
        kEast * (kRadius * wave(turns)) + kNorth * (kRadius * (wave(turns + 0.25) - 1.0)), 0.0);
}

}  // namespace vw::bench
