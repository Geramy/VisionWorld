#pragma once

#include <VWClientCore/View/Journey.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>

namespace vw::client {

/// Which part of the world the player sees. The server may put them somewhere else at
/// any time; what they see follows a moment later, in the dark; see Journey.
class Whereabouts {
public:
    /// The scene begins anew where the player is once they are so far from its beginning: far
    /// from there, small numbers get rough. It moves by whole numbers of these metres.
    static constexpr float kSceneMetres = 32.0F;

    /// What is at the centre until a server says otherwise.
    explicit Whereabouts(const wire::WorldPosition& origin)
        : scene_(origin), next_scene_(origin) {}

    /// Takes in what the network thread heard.
    void hear(const AvatarSnapshot& news) {
        const bool is_from_server = news.tick_rate_hz > 0;
        if (is_from_server) {
            next_visit_ = news.visit;
            next_scene_ = Scene{news.start};
        }
        me_ = news.me;
        news_ = news;
    }

    /// The same where there may be nothing new.
    void hear(const AvatarSnapshot* news) {
        if (news != nullptr) {
            hear(*news);
        }
    }

    /// Moves on by one frame; see Journey::advance(). True when everything must now move
    /// to the new scene(), with the player standing on it.
    bool advance(bool is_asking, bool has_land, float seconds) {
        if (!journey_.advance(next_visit_, is_asking, has_land, seconds)) {
            return false;
        }
        visit_ = next_visit_;
        scene_ = next_scene_;
        return true;
    }

    /// `player` is where they are in the scene. Tells how to take along all places in it when
    /// it begins anew.
    [[nodiscard]] std::optional<SceneMove> follow(const PlayerStance& player) {
        if (std::max(std::abs(player.x), std::abs(player.z)) < kSceneMetres) {
            return std::nullopt;
        }
        const auto whole = [](float metres) { return std::round(metres / kSceneMetres) * kSceneMetres; };
        const auto place = scene_.at({whole(player.x), 0.0F, whole(player.z)});
        const auto before = std::exchange(scene_, scene_.moved_to(place));
        return SceneMove::between(before, scene_);
    }

    /// The others, when there is news of them in the part that is seen.
    [[nodiscard]] std::optional<AvatarSnapshot> take_news() {
        const bool is_elsewhere = news_ && news_->tick_rate_hz > 0 && news_->visit != visit_;
        return is_elsewhere ? std::nullopt : std::exchange(news_, std::nullopt);
    }

    [[nodiscard]] PlayerId me() const { return me_; }
    [[nodiscard]] std::uint32_t visit() const { return visit_; }
    /// Only the drawing side knows it.
    [[nodiscard]] const Scene& scene() const { return scene_; }
    [[nodiscard]] const Journey& journey() const { return journey_; }

private:
    Journey journey_;
    PlayerId me_{};
    std::uint32_t visit_ = 0;
    Scene scene_;
    std::uint32_t next_visit_ = 0;
    Scene next_scene_;
    std::optional<AvatarSnapshot> news_;
};

}  // namespace vw::client
