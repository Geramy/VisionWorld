#include <VWClient/Render/FrameLoop.hpp>

#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Options/MapOptions.hpp>

#include <algorithm>

namespace vw::client {

FrameLoop::FrameLoop(cp_layer_renderer_t layer, HandReader& hands, EyeLevel& eye_level,
                     WorldConnection& connection, const nature::LandGenerator& land,
                     SignNews& sign, const MenuLink& menu, OptionsLink& options)
    : layer_(layer),
      renderer_(layer, cp_layer_renderer_get_device(layer), sign, options),
      controls_(hands, head_),
      maps_(hands, connection),
      eyes_(eye_level),
      menu_(menu),
      side_menu_(hands, menu),
      options_(hands, options, connection.land_link()),
      scripts_(hands, head_),
      motion_(hands),
      pinch_log_(hands),
      connection_(connection),
      land_(cp_layer_renderer_get_device(layer), connection, {land, nature::UsualWorld::start()}),
      showroom_(*menu.dressing_room) {
    MapOptions::add(options.options,
                    {.open_large_map = [this] { maps_.open_large_map(); },
                     .set_mark = [this](const auto& place) { maps_.set_mark(place); }});
}

bool FrameLoop::run() {
    for (;;) {
        state_.note(cp_layer_renderer_get_state(layer_), head_.stance().has_value());
        switch (cp_layer_renderer_get_state(layer_)) {
            case cp_layer_renderer_state_paused:
                watchers_.smoothness.finish();
                cp_layer_renderer_wait_until_running(layer_);
                break;
            case cp_layer_renderer_state_running:
                @autoreleasepool {
                    run_frame();
                }
                break;
            case cp_layer_renderer_state_invalidated:
                watchers_.smoothness.finish();
                return has_drawn_;
        }
    }
}

void FrameLoop::run_frame() {
    cp_frame_t frame = cp_layer_renderer_query_next_frame(layer_);
    if (frame == nullptr) {
        return;
    }
    const auto timing = cp_frame_predict_timing(frame);
    if (timing == nullptr) {
        return;
    }

    watchers_.meter.start_work();
    cp_frame_start_update(frame);
    move_world(timing);
    cp_frame_end_update(frame);
    watchers_.meter.stop_work();

    // Waiting here means the head position is read as late as possible.
    cp_time_wait_until(cp_frame_timing_get_optimal_input_time(timing));

    watchers_.meter.start_work();
    const bool was_drawn = draw(frame);
    watchers_.meter.stop_work();
    if (!was_drawn) {
        return;
    }
    watchers_.end_frame(timing, others_.poses().size());
    if (!has_drawn_) {
        has_drawn_ = true;
        StartupLog::write("Drew the first frame");
    }
    if (const auto& stance = head_.stance()) {
        auto in_world = walker_.room().to_world(*stance);
        in_world.metres_up = walker_.metres_up();
        connection_.player_stands(whereabouts_.visit(), in_world);
    }
}

bool FrameLoop::draw(cp_frame_t frame) {
    const auto ring = maps_.ring();
    WorldMoment moment{seen_room(), edges_.amount(), others_.poses(), talk_.board(), ground_,
                       CloudView::of(sky_, whereabouts_.origin()), whereabouts_.origin(),
                       whereabouts_.journey().darkness(), maps_.moment(),
                       ring.progress > 0.0F ? ring : options_.ring(), side_menu_.looks(),
                       options_.moment(), showroom_.figure(seen_room())};
    if (moment.large_map.new_tiles == nullptr) {
        moment.large_map.new_tiles = land_.take_overview();
    }
    if (!watchers_.meter.shows_people()) {
        moment.others = {};
    }
    if (!watchers_.meter.shows_clouds()) {
        moment.clouds.cover = 0.0F;
    }
    cp_frame_start_submission(frame);
    const auto drawables = cp_frame_query_drawables(frame);
    const auto count = cp_drawable_array_get_count(drawables);
    if (count == 0) {
        // The frame is gone. Even ending its submission would crash.
        return false;
    }
    for (std::size_t i = 0; i < count; ++i) {
        renderer_.draw(cp_drawable_array_get_drawable(drawables, i), head_, moment, watchers_);
    }
    cp_frame_end_submission(frame);
    return true;
}

void FrameLoop::move_world(cp_frame_timing_t timing) {
    const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
    const auto seconds =
        shown_at_ > 0.0 ? static_cast<float>(std::max(shown_at - shown_at_, 0.0)) : 0.0F;
    shown_at_ = shown_at;
    scripts_.advance(seconds, {renderer_.small_map(), renderer_.side_buttons(),
                               maps_.large_map(), renderer_.head(), options_.moment(),
                               others_.poses(), seen_room()});
    pinch_log_.watch(renderer_.head(), seconds);
    options_.press();
    update_maps(seconds);
    side_menu_.update(renderer_.side_buttons(), renderer_.small_map(), seconds);
    if (menu_.is_open) {
        options_.close();
    }
    controls_.set_paused(menu_.is_open);
    change_land();
    travel(seconds);
    move_player(seconds);
    offer_options(seconds);
    eyes_.follow(head_.neck_height(), walker_.is_moving(), seconds);
    move_others(seconds);
    talk_.update(connection_.take_remarks(), others_.poses(), seconds);
    menu_.dressing_room->introduce(renderer_.people());
    showroom_.advance(head_.stance(), seconds);
    if (const auto* weather = connection_.take_weather()) {
        sky_.follow(*weather);
    }
    sky_.advance(seconds);
}

void FrameLoop::change_land() {
    if (const auto* land = land_.take()) {
        ground_.offer(*land);
    }
    if (const auto* far = land_.take_far()) {
        ground_.offer(*far);
    }
    const auto& in_room = head_.stance();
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

void FrameLoop::travel(float seconds) {
    if (const auto* news = connection_.take_avatars()) {
        whereabouts_.hear(*news);
    }
    const auto& in_room = head_.stance();
    const bool has_land = ground_.server_land() != nullptr;
    if (in_room && whereabouts_.advance(connection_.is_asking_to_travel(), has_land, seconds)) {
        ground_.leave_for(whereabouts_.visit());
        walker_.put_at(*in_room, 0.0F, 0.0F);
        controls_.stop_walking_on();
        options_.close();
    }
}

void FrameLoop::update_maps(float seconds) {
    if (const auto& in_room = head_.stance()) {
        maps_.update(renderer_.small_map(), renderer_.side_buttons(),
                     {.head = renderer_.head(), .here = here(), .yaw = walker_.room().to_world(*in_room).yaw},
                     seconds);
    }
}

void FrameLoop::move_player(float seconds) {
    const auto& in_room = head_.stance();
    if (!in_room) {
        return;
    }
    if (const auto* place = connection_.take_correction();
        place != nullptr && !whereabouts_.journey().is_under_way()) {
        NSLog(@"The server moved the player back to %.1f, %.1f", place->x(), place->z());
        walker_.put_at(*in_room, place->x(), place->z());
        controls_.stop_walking_on();
    }
    controls_.notice_absence(shown_at_);
    walker_.set_pace(ComfortSettings::pace());
    auto input = controls_.read(*in_room, seconds);
    if (whereabouts_.journey().is_under_way()) {
        input = {};
    }
    walker_.step(input, *in_room, seconds);
    controls_.notice_speed(walker_.metres_per_second(), seconds);
    edges_.follow(walker_.metres_per_second(), seconds);
    motion_.write(shown_at_, seconds, *in_room, controls_.body(), input, walker_.room(),
                  walker_.view_height());
}

void FrameLoop::offer_options(float seconds) {
    const OptionsDesk::Scene scene{seen_room(),     renderer_.head(), here(),
                                   others_.poses(), ground_,          whereabouts_.origin(),
                                   renderer_.small_map(), renderer_.side_buttons()};
    if (const auto held = maps_.take_held()) {
        options_.show(*held, scene);
    }
    options_.watch(controls_.hand(), controls_.is_walking(), scene, seconds);
}

wire::WorldPosition FrameLoop::here() const {
    const auto place = walker_.room().to_world(head_.stance().value_or(PlayerStance{}));
    return moved_by(whereabouts_.origin(), {place.x, 0, place.z});
}

RoomPlacement FrameLoop::seen_room() const {
    auto room = walker_.room();
    room.set_height(walker_.view_height() + eyes_.lift());
    return room;
}

void FrameLoop::move_others(float seconds) {
    if (const auto news = whereabouts_.take_news()) {
        others_.add(*news);
    }
    others_.advance(seconds);
}

}  // namespace vw::client
