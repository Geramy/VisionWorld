#pragma once

#include <VWBot/Behaviours/CircleBehaviour.hpp>
#include <VWBot/Behaviours/DiveBehaviour.hpp>
#include <VWBot/Behaviours/JumpBehaviour.hpp>
#include <VWBot/Behaviours/StandBehaviour.hpp>
#include <VWBot/Behaviours/TeleportBehaviour.hpp>
#include <VWBot/Behaviours/TravelBehaviour.hpp>
#include <VWBot/Behaviours/WanderBehaviour.hpp>

#include <cstdint>
#include <string_view>
#include <variant>

namespace vw::bot {

/// The behaviour a bot was started with, chosen by name.
class AnyBehaviour {
public:
    static constexpr std::string_view kNames = "mixed, stand, wander, circle, jump, dive, travel or teleport";

    /// `number` sets apart bots of the same kind. "mixed" deals out the honest
    /// behaviours that stay together in turn. Throws std::invalid_argument for an unknown name.
    [[nodiscard]] static AnyBehaviour named(std::string_view name, std::uint32_t number);

    [[nodiscard]] wire::Vec3 step(float seconds) {
        return std::visit([&](auto& behaviour) { return behaviour.step(seconds); }, behaviour_);
    }

    void went(const wire::Vec3& offset) {
        std::visit([&](auto& behaviour) { behaviour.went(offset); }, behaviour_);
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
                     DiveBehaviour, TravelBehaviour, TeleportBehaviour>;

    explicit AnyBehaviour(Variant behaviour) : behaviour_(behaviour) {}

    Variant behaviour_;
};

}  // namespace vw::bot
