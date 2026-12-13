#pragma once

#include <VWShared/Globe/Place.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace vw::bench {

enum class Form : std::uint8_t { Ball, Box, Capsule };

struct Quaternion {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float w = 1.0F;
};

struct SceneBody {
    Form form = Form::Box;
    /// Box: half of each side. Ball: the radius in x. Capsule: the radius in x and half the
    /// way between the middles of its ends in y.
    float size[3]{0.5F, 0.5F, 0.5F};
    float density = 600.0F;
    globe::Place place;
    Quaternion turn;
    globe::Vector speed;
    /// Goes along a circle of 5 m with 1.4 m/s and pushes what is in its way.
    bool is_person = false;
    /// It was stored while it lay still.
    bool is_at_rest = false;
};

/// The same things in the same places for every engine.
struct Scene {
    std::string name;
    std::vector<SceneBody> bodies;
    int steps = 600;
    bool is_level = false;
    /// What has to stay where it was built: the farthest way one of them went counts.
    bool has_to_stand = false;

    /// Hills 12 m high with small bumps on them, or level ground.
    [[nodiscard]] static double height(const globe::Vector& direction, bool is_level);

    /// Nobody and nothing that moves: 1000 boxes that lie still.
    [[nodiscard]] static Scene still();
    /// Balls, boxes and capsules of 20 cm to 1 m that fall on hills.
    [[nodiscard]] static Scene falling(int count);
    [[nodiscard]] static Scene calm(int count, bool is_stored = false);
    /// Ten pyramids of ten rows.
    [[nodiscard]] static Scene pyramids();
    /// Five towers of fifteen boxes.
    [[nodiscard]] static Scene towers();
    /// People who walk through 300 boxes.
    [[nodiscard]] static Scene people(int count);
    /// One ball, 300 m/s to the side and up, for 20 s.
    [[nodiscard]] static Scene thrown();

    [[nodiscard]] static std::vector<Scene> all();
};

/// Where a person is after so many seconds.
[[nodiscard]] globe::Place person_at(const SceneBody& person, double seconds);

}  // namespace vw::bench
