#include <VWBot/Crowd/HandActor.hpp>

#include <VWClientCore/Body/BodyPlace.hpp>

#include <stdexcept>
#include <string>

namespace vw::bot {

HandActor HandActor::named(std::string_view name, std::uint32_t number) {
    using client::ActedBody;
    if (name == "off") {
        return HandActor{};
    }
    if (name == "mixed") {
        return HandActor{ActedBody{number}};
    }
    if (name == "wave") {
        return HandActor{ActedBody{number, ActedBody::Act::Wave}};
    }
    if (name == "talk") {
        return HandActor{ActedBody{number, ActedBody::Act::Talk}};
    }
    if (name == "point") {
        return HandActor{ActedBody{number, ActedBody::Act::Point}};
    }
    throw std::invalid_argument("--hands must be " + std::string{kNames});
}

wire::Vec3 HandActor::step(float yaw, bool is_walking, float seconds) {
    if (!acted_) {
        return {};
    }
    acted_->advance(seconds, is_walking);
    const auto body = acted_->body(yaw);
    const auto leaned = body.eyes - (body_ ? body_->eyes : body.eyes);
    body_ = body;
    const auto way = client::BodyPlace{.yaw = yaw}.to_world({leaned.x, 0.0F, leaned.z});
    return {way.x, 0.0F, way.z};
}

}  // namespace vw::bot
