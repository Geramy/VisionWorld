#pragma once

#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Input/EyeLeveling.hpp>
#include <VWClient/Input/IBody.hpp>
#include <VWClient/Land/LandLoader.hpp>
#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Map/MapDesk.hpp>
#include <VWClient/Menu/SideMenu.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClient/Options/OptionsDesk.hpp>
#include <VWClient/Render/WorldPasses.hpp>
#include <VWClient/Speech/PeopleTalk.hpp>
#include <VWClient/Voice/VoiceDesk.hpp>
#include <VWClient/Weather/CloudView.hpp>
#include <VWClientCore/Look/Showroom.hpp>
#include <VWClientCore/Movement/Walker.hpp>
#include <VWClientCore/Options/MapOptions.hpp>
#include <VWClientCore/View/EdgeFade.hpp>
#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/Whereabouts.hpp>
#include <VWNature/Land/UsualWorld.hpp>

#include <concepts>
#include <optional>

namespace vw::client {

/// A visit to the world as it goes on from frame to frame, on whatever device the player
/// has: they walk, people move, land arrives, and maps and options follow their hands.
template <typename Body>
    requires std::derived_from<Body, IBody<Body>>
class WorldPlay {
public:
    /// All of them must outlive this.
    WorldPlay(Body& body, HandReader& hands, EyeLevel& eye_level, WorldConnection& connection,
              const nature::LandGenerator& land, const MenuLink& menu, OptionsLink& options, id<MTLDevice> device)
        : body_(body),
          connection_(connection),
          maps_(hands, connection),
          eyes_(eye_level),
          menu_(menu),
          side_menu_(hands, menu),
          options_(hands, options, connection.land_link()),
          land_(device, connection, {land, nature::UsualWorld::start()}),
          voices_(*menu.voice),
          showroom_(*menu.dressing_room) {
        MapOptions::add(options.options,
                        {.open_large_map = [this] { maps_.open_large_map(); },
                         .set_mark = [this](const auto& place) { maps_.set_mark(place); }});
    }

    /// Moves everything on by one frame. `seen` is what the player touches.
    void advance(float seconds, const WorldPasses& seen) {
        options_.press();
        update_maps(seconds, seen);
        side_menu_.update(seen.side_buttons(), seen.small_map(), seconds);
        body_.set_paused(menu_.is_open);
        change_land();
        travel(seconds);
        move_player(seconds);
        offer_options(seconds, seen);
        eyes_.follow(body_.neck_height(), walker_.is_moving(), seconds);
        move_others(seconds);
        voices_.update({others_.poses(), seen.head(), seen_room(), body_.stance(), ground_},
                       connection_.take_remarks());
        talk_.update(voices_.take_remarks(), voices_.people(), seconds);
        menu_.dressing_room->introduce(seen.people());
        showroom_.advance(body_.stance(), seconds);
        if (const auto* weather = connection_.take_weather()) {
            sky_.follow(*weather);
        }
        sky_.advance(seconds);
    }

    /// For one frame. Takes the land for the large map that arrived since the last call.
    [[nodiscard]] WorldMoment moment() {
        const auto ring = maps_.ring();
        WorldMoment moment{seen_room(), edges_.amount(), voices_.people(), talk_.board(), ground_,
                           CloudView::of(sky_, whereabouts_.origin()), whereabouts_.origin(),
                           whereabouts_.journey().darkness(), maps_.moment(),
                           ring.progress > 0.0F ? ring : options_.ring(), side_menu_.looks(),
                           options_.moment(), showroom_.figure(seen_room()), body_.goal_mark(ground_)};
        if (moment.large_map.new_tiles == nullptr) {
            moment.large_map.new_tiles = land_.take_overview();
        }
        return moment;
    }

    /// Where the player stands now that they have seen the frame.
    void tell_server() {
        if (const auto& stance = body_.stance()) {
            auto in_world = walker_.room().to_world(*stance);
            in_world.metres_up = walker_.metres_up();
            connection_.player_stands(whereabouts_.visit(), in_world);
        }
    }

    /// How they hold themselves. Empty when nobody is to know.
    void tell_server(const std::optional<avatar::TrackedBody>& body) { connection_.player_holds(body); }

    /// Where the player is in the world.
    [[nodiscard]] wire::WorldPosition here() const {
        const auto place = walker_.room().to_world(body_.stance().value_or(PlayerStance{}));
        return moved_by(whereabouts_.origin(), {place.x, 0, place.z});
    }
    /// Where the player's room is seen to stand.
    [[nodiscard]] RoomPlacement seen_room() const {
        auto room = walker_.room();
        room.set_height(walker_.view_height() + eyes_.lift());
        return room;
    }
    /// How others know the player.
    [[nodiscard]] PlayerId me() const { return me_; }
    /// How high the player usually has their eyes in their room.
    [[nodiscard]] float usual_eyes() const { return eyes_.usual(); }
    /// How much higher the eyes of their avatar are.
    [[nodiscard]] float eye_lift() const { return eyes_.lift(); }
    [[nodiscard]] std::span<const AvatarPose> people() const { return others_.poses(); }
    [[nodiscard]] const LargeMap& large_map() const { return maps_.large_map(); }
    [[nodiscard]] std::optional<OptionsMoment> options() const { return options_.moment(); }
    [[nodiscard]] const Walker<WorldGround>& walker() const { return walker_; }
    /// What the player asked for in the last frame.
    [[nodiscard]] const WalkInput& input() const { return input_; }

private:
    void change_land() {
        if (const auto* land = land_.take()) {
            ground_.offer(*land);
        }
        if (const auto* far = land_.take_far()) {
            ground_.offer(*far);
        }
        const auto& in_room = body_.stance();
        if (!in_room) {
            return;
        }
        const bool is_own = whereabouts_.visit() == 0;
        if (is_own) {
            land_.stand_at(here());
        }
        const auto place = walker_.room().to_world(*in_room);
        if (ground_.update(place.x, place.z)) {
            StartupLog::write(is_own ? "The app's own land is ready" : "The server's land has arrived");
            walker_.put_at(*in_room, place.x, place.z);
        }
    }

    void travel(float seconds) {
        if (const auto* news = connection_.take_avatars()) {
            whereabouts_.hear(*news);
            me_ = news->me;
        }
        const auto& in_room = body_.stance();
        const bool has_land = ground_.server_land() != nullptr;
        if (in_room &&
            whereabouts_.advance(connection_.is_asking_to_travel(), has_land, seconds)) {
            ground_.leave_for(whereabouts_.visit());
            walker_.put_at(*in_room, 0.0F, 0.0F);
            body_.notice_move();
            options_.close();
        }
    }

    void update_maps(float seconds, const WorldPasses& seen) {
        if (const auto& in_room = body_.stance()) {
            maps_.update(seen.small_map(), seen.side_buttons(),
                         {.head = seen.head(),
                          .here = here(),
                          .yaw = walker_.room().to_world(*in_room).yaw},
                         seconds);
        }
    }

    void move_player(float seconds) {
        const auto& in_room = body_.stance();
        if (!in_room) {
            return;
        }
        if (const auto* place = connection_.take_correction();
            place != nullptr && !whereabouts_.journey().is_under_way()) {
            NSLog(@"The server moved the player back to %.1f, %.1f", place->x(), place->z());
            walker_.put_at(*in_room, place->x(), place->z());
            body_.notice_move();
        }
        walker_.set_pace(ComfortSettings::pace());
        const WalkAim<WorldGround> aim{seen_room(), walker_.room().to_world(*in_room), others_.poses(),
                                       ground_, whereabouts_.origin()};
        input_ = body_.read(*in_room, aim, seconds);
        if (whereabouts_.journey().is_under_way()) {
            input_ = {};
        }
        walker_.step(input_, *in_room, seconds);
        body_.notice_speed(walker_.metres_per_second(), seconds);
        edges_.follow(walker_.metres_per_second(), seconds);
    }

    void offer_options(float seconds, const WorldPasses& seen) {
        const OptionsDesk::Scene scene{seen_room(),     seen.head(), here(),
                                       others_.poses(), ground_,     whereabouts_.origin(),
                                       seen.small_map(), seen.side_buttons(),
                                       seen.board_fit()};
        if (const auto held = maps_.take_held()) {
            options_.show(*held, scene);
        }
        if (menu_.is_open) {
            options_.pause();
        } else {
            options_.watch(body_.walking_pinch(), scene, seconds);
        }
    }

    void move_others(float seconds) {
        if (const auto news = whereabouts_.take_news()) {
            others_.add(*news);
        }
        others_.advance(seconds);
    }

    Body& body_;
    WorldConnection& connection_;
    MapDesk maps_;
    EyeLeveling eyes_;
    const MenuLink& menu_;
    SideMenu side_menu_;
    OptionsDesk options_;
    WorldGround ground_;
    Walker<WorldGround> walker_{ground_};
    WalkInput input_;
    EdgeFade edges_;
    LandLoader land_;
    PlayerId me_{};
    AvatarMotion others_;
    PeopleTalk talk_;
    VoiceDesk voices_;
    Showroom showroom_;
    SharedSky sky_{CloudView::weather_now()};
    /// Until a server says otherwise, where players usually start.
    Whereabouts whereabouts_{nature::UsualWorld::start()};
};

}  // namespace vw::client
