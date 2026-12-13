#pragma once

#include <VWClientCore/Movement/LevelStep.hpp>
#include <VWSchemas/common/Space_generated.h>

#include <optional>

namespace vw::client {

/// What stands on the land and can be in somebody's way. Places are metres from where the
/// player entered the world, `feet` is where somebody stands, and `scale` is how large they
/// are. CRTP base. Derived provides:
///   LevelStep do_allowed(const wire::Vec3& feet, const LevelStep& step, float scale) const;
///   std::optional<float> do_floor_at(const wire::Vec3& feet, float land, float scale) const;
///   float do_room_above(const wire::Vec3& feet, float metres, float scale) const;
template <typename Derived>
class IObstacles {
public:
    /// How much of `step` is free. They slide along what is in the way.
    [[nodiscard]] LevelStep allowed(const wire::Vec3& feet, const LevelStep& step,
                                    float scale) const {
        return derived().do_allowed(feet, step, scale);
    }
    /// The height of the highest thing that they can stand on there, down to the `land`.
    [[nodiscard]] std::optional<float> floor_at(const wire::Vec3& feet, float land,
                                                float scale) const {
        return derived().do_floor_at(feet, land, scale);
    }
    /// How much of `metres` somebody can rise before their head meets something.
    [[nodiscard]] float room_above(const wire::Vec3& feet, float metres, float scale) const {
        return derived().do_room_above(feet, metres, scale);
    }

private:
    friend Derived;
    IObstacles() = default;

    [[nodiscard]] const Derived& derived() const { return static_cast<const Derived&>(*this); }
};

/// Nothing is in the way.
struct OpenAir : IObstacles<OpenAir> {
    [[nodiscard]] static const OpenAir& everywhere() {
        static const OpenAir air;
        return air;
    }

private:
    friend IObstacles<OpenAir>;

    [[nodiscard]] LevelStep do_allowed(const wire::Vec3&, const LevelStep& step, float) const {
        return step;
    }
    [[nodiscard]] std::optional<float> do_floor_at(const wire::Vec3&, float, float) const {
        return std::nullopt;
    }
    [[nodiscard]] float do_room_above(const wire::Vec3&, float metres, float) const {
        return metres;
    }
};

}  // namespace vw::client
