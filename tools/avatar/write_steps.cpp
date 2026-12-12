// Writes the poses that the app makes up for people on the move, for check_openings.py:
//   cmake --build <build> --target vw_write_steps
//   <build>/tools/avatar/vw_write_steps > tools/avatar/people/steps.json
// Run it again when the way people walk has changed.
#include "PlaneGround.hpp"

#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Body/Gait.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <string_view>

namespace {

using namespace vw;

struct Movement {
    const char* name;
    float speed;        // Metres a second.
    float turn;         // Radians a second.
    float rise;         // Of the ground, in metres for each metre.
    bool looks_around;  // At somebody beside the way.
    bool jumps;
};

constexpr std::array kMovements{
    Movement{"stroll", 0.8F, 0.0F, 0.0F, false, false},        Movement{"walk", 1.4F, 0.0F, 0.0F, false, false},
    Movement{"walk_uphill", 1.4F, 0.0F, -0.3F, false, false},
    Movement{"walk_downhill", 1.4F, 0.0F, 0.3F, false, false},
    Movement{"walk_left", 1.4F, 0.6F, 0.0F, true, false},      Movement{"jog", 2.6F, 0.0F, 0.0F, false, false},
    Movement{"run", 4.5F, 0.0F, 0.0F, false, false},           Movement{"run_left", 4.0F, 1.0F, 0.0F, true, false},
    Movement{"run_right", 4.0F, -1.0F, 0.0F, true, false},     Movement{"jump", 2.6F, 0.0F, 0.0F, false, true}};
constexpr std::size_t kPosesOfEach = 10;
constexpr float kFrameSeconds = 1.0F / 90.0F;

class Walk {
public:
    explicit Walk(const Movement& movement) : movement_(movement), ground_(0.0F, movement.rise) {}

    void go(float seconds, bool may_jump) {
        for (auto left = seconds; left > 0.0F; left -= kFrameSeconds) {
            step(may_jump);
        }
    }
    [[nodiscard]] const avatar::BodyPose& pose() const { return motion_.pose(); }

private:
    void step(bool may_jump) {
        auto up = 0.0F;
        if (may_jump && movement_.jumps) {
            in_air_ += kFrameSeconds;
            up = std::max(0.0F, 3.5F * in_air_ - 4.9F * in_air_ * in_air_);
        }
        place_.yaw += movement_.turn * kFrameSeconds;
        place_.feet.x -= std::sin(place_.yaw) * movement_.speed * kFrameSeconds;
        place_.feet.z -= std::cos(place_.yaw) * movement_.speed * kFrameSeconds;
        place_.feet.y = ground_.at(place_.feet.x, place_.feet.z).height + up;
        client::BodyMotion::Moment moment{.place = place_, .metres_up = up, .somebody = {}, .seconds = kFrameSeconds};
        if (movement_.looks_around) {
            moment.somebody = place_.to_world({movement_.turn > 0.0F ? -1.5F : 1.5F, 1.64F, 1.0F});
        }
        motion_.advance(moment, ground_);
    }

    Movement movement_;
    client::PlaneGround ground_;
    client::BodyPlace place_;
    client::BodyMotion motion_{client::BodyShape{}, 1};
    float in_air_ = 0.0F;
};

bool is_finger(std::string_view name) {
    constexpr std::array kParts{"Metacarpal", "Proximal", "Intermediate", "Distal"};
    return std::ranges::any_of(kParts, [name](std::string_view part) { return name.ends_with(part); });
}

void write(const avatar::BodyPose& pose) {
    const auto& hips = pose.hips();
    std::printf("{\"hips\": [%.3f, %.3f, %.3f], \"turns\": {", hips.x, hips.y, hips.z);
    const char* between = "";
    for (std::size_t i = 0; i < avatar::Skeleton::kBones.size(); ++i) {
        const auto bone = avatar::Skeleton::kBones.id_at(i);
        const auto turn = pose.rotation(bone);
        const std::string name{avatar::Skeleton::kBones.name_of(bone)};
        if (std::abs(turn.w) > 0.9999F || is_finger(name)) {
            continue;
        }
        std::printf("%s\"%s\": [%.3f, %.3f, %.3f, %.3f]", between, name.c_str(), turn.w, turn.x, turn.y, turn.z);
        between = ", ";
    }
    std::printf("}}");
}

}  // namespace

int main() {
    const char* between = "{\n";
    for (const auto& movement : kMovements) {
        std::printf("%s\"%s\": [", between, movement.name);
        Walk walk{movement};
        walk.go(4.0F, false);
        const auto cycle = client::Gait::at(movement.speed).cycle_metres / movement.speed;
        for (std::size_t i = 0; i < kPosesOfEach; ++i) {
            std::printf(i == 0 ? "\n" : ",\n");
            write(walk.pose());
            walk.go(cycle / static_cast<float>(kPosesOfEach), true);
        }
        std::printf("]");
        between = ",\n";
    }
    std::printf("\n}\n");
}
