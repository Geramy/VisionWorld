#pragma once

#include <VWBot/Behaviours/IBotBehaviour.hpp>

#include <cstdint>

namespace vw::bot {

/// Walks to its place in the Showcase, turns to the middle and stays there.
class ShowBehaviour : public IBotBehaviour<ShowBehaviour> {
public:
    static constexpr bool kBreaksRules = false;

    explicit ShowBehaviour(std::uint32_t number) : number_(number) {}

private:
    friend class IBotBehaviour<ShowBehaviour>;

    [[nodiscard]] wire::Vec3 do_step(float seconds);
    void do_is_at(const wire::Vec3& from_middle) { here_ = from_middle; }
    [[nodiscard]] std::optional<float> do_yaw() const;
    [[nodiscard]] bool do_is_around_start() const { return true; }

    std::uint32_t number_;
    wire::Vec3 here_{};
    bool is_there_ = false;
};

}  // namespace vw::bot
