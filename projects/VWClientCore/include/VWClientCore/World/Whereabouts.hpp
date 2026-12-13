#pragma once

#include <VWClientCore/View/Journey.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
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
        : origin_(at_height(origin, 0.0F)), next_origin_(origin_) {}

    /// Takes in what the network thread heard.
    void hear(const AvatarSnapshot& news) {
        const bool is_from_server = news.tick_rate_hz > 0;
        if (is_from_server) {
            next_visit_ = news.visit;
            next_origin_ = at_height(news.start, 0.0F);
        }
        me_ = news.me;
        news_ = news;
    }

    /// Moves on by one frame; see Journey::advance(). True when everything must now move
    /// to the new origin(), with the player standing on it.
    bool advance(bool is_asking, bool has_land, float seconds) {
        if (!journey_.advance(next_visit_, is_asking, has_land, seconds)) {
            return false;
        }
        visit_ = next_visit_;
        origin_ = next_origin_;
        return true;
    }

    /// `player` is where they are in the scene. Tells how to take along all places in it when
    /// they must now be measured from a new origin().
    [[nodiscard]] std::optional<SceneMove> follow(const PlayerStance& player) {
        if (std::max(std::abs(player.x), std::abs(player.z)) < kSceneMetres) {
            return std::nullopt;
        }
        const auto whole = [](float metres) { return std::round(metres / kSceneMetres) * kSceneMetres; };
        const auto before = std::exchange(
            origin_, moved_by(origin_, {whole(player.x), 0.0F, whole(player.z)}));
        return SceneMove::between(before, origin_);
    }

    /// The others, when there is news of them in the part that is seen.
    [[nodiscard]] std::optional<AvatarSnapshot> take_news() {
        const bool is_elsewhere = news_ && news_->tick_rate_hz > 0 && news_->visit != visit_;
        return is_elsewhere ? std::nullopt : std::exchange(news_, std::nullopt);
    }

    [[nodiscard]] PlayerId me() const { return me_; }
    [[nodiscard]] std::uint32_t visit() const { return visit_; }
    /// The place in the world that is drawn at the centre, at height 0. Only the drawing side
    /// knows it.
    [[nodiscard]] const wire::WorldPosition& origin() const { return origin_; }
    [[nodiscard]] const Journey& journey() const { return journey_; }

private:
    Journey journey_;
    PlayerId me_{};
    std::uint32_t visit_ = 0;
    wire::WorldPosition origin_;
    std::uint32_t next_visit_ = 0;
    wire::WorldPosition next_origin_;
    std::optional<AvatarSnapshot> news_;
};

}  // namespace vw::client
