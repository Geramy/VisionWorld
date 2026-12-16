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
#include <VWClient/Things/BuildPlay.hpp>
#include <VWClient/Voice/VoiceDesk.hpp>
#include <VWClient/Waypoints/WaypointDesk.hpp>
#include <VWClient/Weather/CloudView.hpp>
#include <VWClientCore/Import/PreviewDesk.hpp>
#include <VWClientCore/Look/Showroom.hpp>
#include <VWClientCore/Movement/WalkFacts.hpp>
#include <VWClientCore/Movement/Walker.hpp>
#include <VWClientCore/View/EdgeFade.hpp>
#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/Whereabouts.hpp>
#include <VWClientCore/Land/LandAhead.hpp>

#include <concepts>
#include <memory>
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
              const nature::LandMaker& land, const MenuLink& menu, OptionsLink& options,
              PreviewLink& previews, id<MTLDevice> device)
        : body_(body),
          hands_(hands),
          connection_(connection),
          maps_(hands, connection, options.options, Body::kButtons == SideButtons::Form::Bar),
          eyes_(eye_level),
          menu_(menu),
          side_menu_(hands, menu, Body::kButtons),
          options_(hands, options, connection.land_link()),
          building_(hands, options, connection, device),
          preview_(previews),
          waypoints_(connection, *menu.waypoints, maps_, options.options),
          land_(device, connection, {land, LandAhead::start()}),
          voices_(std::make_unique<VoiceDesk>(*menu.voice, connection.neighbours(), options.options)),
          showroom_(*menu.dressing_room) {}

    // On a screen, before reading the sticks that can both navigate and turn the view.
    void controller_before_motion(const WorldPasses& seen) {
        body_.set_paused(options_.controller(menu_, side_menu_, waypoints_, options_scene(seen)));
    }
    /// Moves everything on by one frame. `seen` is what the player touches.
    void advance(float seconds, const WorldPasses& seen) {
        hands_.next_frame(seen.head());
        options_.press();
        update_maps(seconds, seen);
        side_menu_.update(seen.side_buttons(), seen.small_map(), seen.head(), seconds);
        waypoints_.press(hands_.claims(), menu_.is_open, seconds);
        building_.update({seen_room(), seen.head(), whereabouts_.scene()}, ground_, menu_.is_open,
                         seconds, me(), connection_.loose_play().shown());
        if constexpr (!Body::kDragsOnGlass) { controller_before_motion(seen); }
        change_land();
        travel(seconds);
        carry_scene();
        preview_.update(hands_.claims(), {seen_room(), seen.head(), whereabouts_.scene(), Body::kDragsOnGlass},
                        ground_);
        move_player(seconds);
        connection_.loose_play().step_loose(me(), ground_.terrain(), body_.stance(), hands_.places(),
            walker_.room(), whereabouts_.scene(), seconds, &hands_.claims(), menu_.is_open);
        offer_options(seconds, seen);
        waypoints_.update({seen_room(), seen.head(), whereabouts_.scene(), ground_, options().has_value()}, seconds);
        eyes_.follow(body_.neck_height(), walker_.is_moving(), seconds);
        others_.add(whereabouts_.take_news(), whereabouts_.scene());
        others_.advance(seconds);
        connection_.count_steps_back(others_.take_steps_back());
        voices_->update({others_.poses(), seen.head(), seen_room(), body_.stance(), ground_},
                         connection_.take_remarks());
        talk_.update(voices_->take_remarks(), voices_->people(), seconds);
        menu_.dressing_room->introduce(seen.people());
        showroom_.advance(body_.stance(), seconds);
        sky_.advance(seconds, connection_.take_weather());
    }
    /// For one frame. Takes the land for the large map that arrived since the last call.
    [[nodiscard]] WorldMoment moment() {
        const auto ring = maps_.ring();
        WorldMoment moment{seen_room(), edges_.amount(), voices_->people(), talk_.board(), ground_,
                           CloudView::of(sky_, whereabouts_.scene()), whereabouts_.scene(),
                           whereabouts_.journey().darkness(), maps_.moment(),
                           ring.progress > 0.0F ? ring : options_.ring(), side_menu_.looks(),
                           side_menu_.microphone(), options_.moment(),
                           showroom_.figure(seen_room()), body_.goal_mark(ground_), preview_.moment()};
        building_.show_in(moment);
        moment.loose = connection_.loose_play().shown();
        moment.waypoints = waypoints_.shown();
        if (moment.large_map.new_tiles == nullptr) { moment.large_map.new_tiles = land_.take_overview(); }
        return moment;
    }
    /// Where the player stands now that they have seen the frame.
    void tell_server() {
        if (const auto& stance = body_.stance()) {
            const auto yaw = whereabouts_.scene().yaw_at(here(), walker_.room().to_world(*stance).yaw);
            connection_.player_stands(whereabouts_.visit(), {here(), yaw, walker_.metres_above_land(),
                                                              walker_.second_jump()});
        }
    }
    /// How they hold themselves. Empty when nobody is to know.
    void tell_server(const std::optional<avatar::TrackedBody>& body) { connection_.player_holds(body); }
    [[nodiscard]] wire::WorldPosition here() const {
        const auto place = walker_.room().to_world(body_.stance().value_or(PlayerStance{}));
        return whereabouts_.scene().at({place.x, 0, place.z});
    }
    [[nodiscard]] RoomPlacement seen_room() const {
        auto room = walker_.room();
        room.set_height(walker_.view_height() + eyes_.lift());
        return room;
    }
    [[nodiscard]] PlayerId me() const { return whereabouts_.me(); }
    [[nodiscard]] float usual_eyes() const { return eyes_.usual(); }
    [[nodiscard]] float eye_lift() const { return eyes_.lift(); }
    [[nodiscard]] std::span<const AvatarPose> people() const { return others_.poses(); }
    [[nodiscard]] const LargeMap& large_map() const { return maps_.large_map(); }
    [[nodiscard]] const PreviewDesk& preview() const { return preview_; }
    [[nodiscard]] std::optional<OptionsMoment> options() const { return options_.moment(); }
    [[nodiscard]] const Walker<WorldGround, ThingsInTheWay>& walker() const { return walker_; }
    [[nodiscard]] const WalkFacts& walk_facts() const { return walk_facts_; }
    [[nodiscard]] std::span<const ButtonLook> buttons() const { return side_menu_.looks(); }
    [[nodiscard]] const WalkInput& input() const { return input_; }

private:
    void change_land() {
        land_.hand_to(ground_);
        if (whereabouts_.visit() == 0) { land_.stand_at(here()); }
        if (const auto& in_room = body_.stance(); in_room && ground_.update(here())) {
            StartupLog::write(whereabouts_.visit() == 0 ? "The app's own land is ready"
                                                        : "The server's land has arrived");
            const auto place = walker_.room().to_world(*in_room);
            walker_.put_at(*in_room, place.x, place.z);
        }
    }
    void travel(float seconds) {
        whereabouts_.hear(connection_.take_avatars());
        const auto& in_room = body_.stance();
        if (in_room && whereabouts_.advance(connection_.is_asking_to_travel(),
                                            ground_.server_land() != nullptr, seconds)) {
            ground_.leave_for(whereabouts_.visit(), whereabouts_.scene());
            walker_.put_at(*in_room, 0.0F, 0.0F);
            body_.notice_move();
            options_.close();
        }
    }
    /// The scene begins anew near the player as they get on. The app's built-in ground cannot.
    void carry_scene() {
        if (const auto& in_room = body_.stance(); in_room && ground_.server_land() != nullptr) {
            if (const auto move = whereabouts_.follow(walker_.room().to_world(*in_room))) {
                move->tell(ground_, building_, walker_, body_, others_, options_, *voices_);
            }
        }
    }
    void update_maps(float seconds, const WorldPasses& seen) {
        if (const auto& in_room = body_.stance())
            maps_.update(seen.small_map(), seen.side_buttons(),
                         {.head = seen.head(), .here = here(), .yaw = walker_.room().to_world(*in_room).yaw}, seconds);
    }

    void move_player(float seconds) {
        const auto& in_room = body_.stance();
        if (!in_room) { return; }
        const bool is_away = whereabouts_.journey().is_under_way();
        const auto* place = connection_.take_correction();
        const bool is_put_back = place != nullptr && !is_away;
        if (is_put_back) {
            const auto back = whereabouts_.scene().from(*place);
            NSLog(@"The server moved the player back to %.1f, %.1f", back.x(), back.z());
            walker_.put_at(*in_room, back.x(), back.z());
            body_.notice_move();
        }
        const WalkAim<WorldGround> aim{seen_room(), walker_.room().to_world(*in_room), others_.poses(),
                                       ground_, whereabouts_.scene()};
        input_ = is_away ? WalkInput{} : body_.read(*in_room, aim, seconds);
        if (const auto seat = building_.seated_pose(me(), whereabouts_.scene(), connection_.loose_play().shown())) {
            const bool just_sat = seated_thing_ != seat->thing;
            seated_thing_ = seat->thing;
            if (input_.jump.jumps) { building_.request_stand(seat->thing); }
            else walker_.sit_at(*in_room, seat->x, seat->y, seat->z, ground_.at(seat->x, seat->z).height,
                                just_sat ? std::optional{seat->yaw} : std::nullopt);
            walk_facts_ = {}; body_.notice_speed(0.0F, seconds); edges_.follow(0.0F, seconds);
            return;
        }
        seated_thing_ = ThingId{};
        walker_.set_pace(input_.uses_screen_controller ? ComfortSettings::controller_pace() : ComfortSettings::pace());
        walker_.step(input_, *in_room, seconds);
        walk_facts_ = {walker_.metres_per_second() * seconds, input_.right != 0.0F || input_.forward != 0.0F,
                       is_away, is_put_back};
        body_.notice_speed(walker_.metres_per_second(), seconds);
        edges_.follow(walker_.metres_per_second(), seconds);
        *menu_.metres_walked = *menu_.metres_walked + walker_.metres_per_second() * seconds;
    }
    [[nodiscard]] OptionsDesk::Scene options_scene(const WorldPasses& seen) {
        return {seen_room(), seen.head(), here(), others_.poses(), ground_, whereabouts_.scene(),
                seen.small_map(), seen.side_buttons(), seen.board_fit(), &building_.things(),
                connection_.loose_play().shown(), building_.meshes()};
    }
    void offer_options(float seconds, const WorldPasses& seen) {
        const auto scene = options_scene(seen);
        options_.describe_for_lemon(scene);
        options_.show(maps_.take_held(), scene);
        options_.show(waypoints_.take_held(), scene);
        if (auto menu = building_.take_quick_menu()) { options_.show(std::move(*menu), scene); }
        if (menu_.is_open) { options_.pause(); } else { options_.watch(body_.walking_pinch(), scene, seconds); }
    }
    Body& body_;
    HandReader& hands_;
    WorldConnection& connection_;
    MapDesk maps_;
    EyeLeveling eyes_;
    const MenuLink& menu_;
    SideMenu side_menu_;
    OptionsDesk options_;
    BuildPlay building_;
    PreviewDesk preview_;
    WaypointDesk waypoints_;
    WorldGround ground_{Scene{LandAhead::start()}};
    Walker<WorldGround, ThingsInTheWay> walker_{ground_, building_.in_the_way()};
    WalkInput input_;
    WalkFacts walk_facts_;
    EdgeFade edges_;
    LandLoader land_;
    AvatarMotion others_;
    PeopleTalk talk_;
    /// Elsewhere, as this lives on the small stack of the drawing thread.
    std::unique_ptr<VoiceDesk> voices_;
    Showroom showroom_;
    SharedSky sky_{CloudView::weather_now()};
    /// Until a server says otherwise, where players usually start.
    Whereabouts whereabouts_{LandAhead::start()};
    ThingId seated_thing_{};
};

}  // namespace vw::client
