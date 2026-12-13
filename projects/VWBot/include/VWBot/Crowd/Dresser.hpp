#pragma once

#include <VWShared/Avatar/WearLook.hpp>

#include <optional>
#include <utility>

namespace vw::bot {

/// Tells the server once how a bot looks. It remembers that only for those who say who they
/// are, so guests look as the app chooses.
class Dresser {
public:
    explicit Dresser(std::optional<avatar::AvatarLook> look = {}) : look_(std::move(look)) {}

    /// Call it after the client has received.
    template <typename Client>
    void run(Client& client) {
        const auto& looks = client.known().looks;
        if (!look_ || !client.known_land().person_of(client.player()) || !looks.knows(client.player())) {
            return;
        }
        const auto now = looks.of(client.player());
        if (now == nullptr || *now != *look_) {
            client.ask(avatar::WearLook{*look_});
        }
        look_.reset();
    }

private:
    std::optional<avatar::AvatarLook> look_;
};

}  // namespace vw::bot
