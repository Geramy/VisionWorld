#include <VWBot/Behaviours/AnyBehaviour.hpp>

#include <VWBot/Crowd/Showcase.hpp>

#include <array>
#include <stdexcept>
#include <string>

namespace vw::bot {

AnyBehaviour AnyBehaviour::named(std::string_view name, std::uint32_t number) {
    if (name == "mixed") {
        constexpr std::array<std::string_view, 3> honest{"wander", "circle", "stand"};
        return named(honest.at(number % honest.size()), number);
    }
    if (name == "stand") {
        return AnyBehaviour{StandBehaviour{}};
    }
    if (name == "show") {
        return number < Showcase::kBots ? AnyBehaviour{ShowBehaviour{number}}
                                        : AnyBehaviour{WanderBehaviour{number, Showcase::kClearMetres}};
    }
    if (name == "wander") {
        return AnyBehaviour{WanderBehaviour{number}};
    }
    if (name == "circle") {
        return AnyBehaviour{CircleBehaviour{3.0F + static_cast<float>(number % 10)}};
    }
    if (name == "jump") {
        return AnyBehaviour{JumpBehaviour{3.0F + static_cast<float>(number % 10)}};
    }
    if (name == "travel") {
        return AnyBehaviour{TravelBehaviour{number}};
    }
    if (name == "teleport") {
        return AnyBehaviour{TeleportBehaviour{}};
    }
    throw std::invalid_argument("--behaviour must be " + std::string{kNames});
}

}  // namespace vw::bot
