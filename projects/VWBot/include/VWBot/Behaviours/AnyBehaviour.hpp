#pragma once

#include <VWBot/Behaviours/CircleBehaviour.hpp>
#include <VWBot/Behaviours/JumpBehaviour.hpp>
#include <VWBot/Behaviours/ShowBehaviour.hpp>
#include <VWBot/Behaviours/StandBehaviour.hpp>
#include <VWBot/Behaviours/TeleportBehaviour.hpp>
#include <VWBot/Behaviours/TravelBehaviour.hpp>
#include <VWBot/Behaviours/WanderBehaviour.hpp>

#include <cstdint>
#include <optional>
#include <string_view>
#include <variant>

namespace vw::bot {

/// The behaviour a bot was started with, chosen by name.
class AnyBehaviour {
public:
    static constexpr std::string_view kNames = "mixed, stand, show, wander, circle, jump, travel or teleport";

    /// `number` sets apart bots of the same kind. "mixed" deals out the honest
    /// behaviours that stay together in turn. With "show" the first ones are the Showcase, and
    /// the others wander around it. Throws std::invalid_argument for an unknown name.
    [[nodiscard]] static AnyBehaviour named(std::string_view name, std::uint32_t number);

    [[nodiscard]] wire::Vec3 step(float seconds) {
        return std::visit([&](auto& behaviour) { return behaviour.step(seconds); }, behaviour_);
    }

    void is_at(const wire::Vec3& from_middle) {
        std::visit([&](auto& behaviour) { behaviour.is_at(from_middle); }, behaviour_);
    }
    [[nodiscard]] bool is_around_start() const {
        return std::visit([](const auto& behaviour) { return behaviour.is_around_start(); }, behaviour_);
    }
    [[nodiscard]] std::optional<float> yaw() const {
        return std::visit([](const auto& behaviour) { return behaviour.yaw(); }, behaviour_);
    }

    [[nodiscard]] float height() const {
        return std::visit([](const auto& behaviour) { return behaviour.height(); }, behaviour_);
    }

    [[nodiscard]] bool breaks_rules() const {
        return std::visit([](const auto& behaviour) { return behaviour.breaks_rules(); },
                          behaviour_);
    }

private:
    using Variant =
        std::variant<StandBehaviour, WanderBehaviour, CircleBehaviour, JumpBehaviour,
                     TravelBehaviour, TeleportBehaviour, ShowBehaviour>;

    explicit AnyBehaviour(Variant behaviour) : behaviour_(behaviour) {}

    Variant behaviour_;
};

}  // namespace vw::bot
