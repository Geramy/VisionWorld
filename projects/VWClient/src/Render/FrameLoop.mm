#include <VWClient/Render/FrameLoop.hpp>

#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Jump/NeckHeight.hpp>

#include <algorithm>
#include <format>

namespace vw::client {
namespace {

const char* name_of(cp_layer_renderer_state state) {
    switch (state) {
        case cp_layer_renderer_state_paused:
            return "The world is paused";
        case cp_layer_renderer_state_running:
            return "The world is running";
        case cp_layer_renderer_state_invalidated:
            return "The world is closing";
    }
    return "The world is in an unknown state";
}

}  // namespace

FrameLoop::FrameLoop(cp_layer_renderer_t layer, HandReader& hands, EyeLevel& eye_level,
                     WorldConnection& connection, SignNews& sign, const MenuLink& menu)
    : layer_(layer),
      renderer_(layer, cp_layer_renderer_get_device(layer), sign),
      controls_(hands, head_),
      maps_(hands, connection),
      eye_level_(eye_level),
      menu_(menu),
      menu_button_(hands, menu),
      scripted_button_(hands),
      script_(hands, head_),
      motion_(hands),
      connection_(connection),
      land_(cp_layer_renderer_get_device(layer), connection) {}

bool FrameLoop::run() {
    for (;;) {
        log_changes();
        switch (cp_layer_renderer_get_state(layer_)) {
            case cp_layer_renderer_state_paused:
                smoothness_.finish();
                cp_layer_renderer_wait_until_running(layer_);
                break;
            case cp_layer_renderer_state_running:
                @autoreleasepool {
                    run_frame();
                }
                break;
            case cp_layer_renderer_state_invalidated:
                smoothness_.finish();
                return has_drawn_;
        }
    }
}

void FrameLoop::log_changes() {
    const auto state = cp_layer_renderer_get_state(layer_);
    if (logged_state_ != state) {
        logged_state_ = state;
        StartupLog::write(name_of(state));
    }
    if (!has_found_head_ && head_.stance()) {
        has_found_head_ = true;
        StartupLog::write("Head tracking works");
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

    meter_.start_work();
    cp_frame_start_update(frame);
    move_world(timing);
    cp_frame_end_update(frame);
    meter_.stop_work();

    // Waiting here means the head position is read as late as possible.
    cp_time_wait_until(cp_frame_timing_get_optimal_input_time(timing));

    meter_.start_work();
    const bool was_drawn = draw(frame);
    meter_.stop_work();
    if (!was_drawn) {
        return;
    }
    meter_.end_frame(timing, others_.poses().size());
    smoothness_.add(cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing)));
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
    auto room = walker_.room();
    room.set_height(walker_.view_height() + eye_level_.lift());
    WorldMoment moment{room, edges_.amount(), others_.poses(), ground_,
                       CloudView::of(sky_, whereabouts_.origin()), whereabouts_.origin(),
                       whereabouts_.journey().darkness(), maps_.moment(), maps_.ring(),
                       menu_button_.pressed()};
    if (!meter_.shows_people()) {
        moment.others = {};
    }
    if (!meter_.shows_clouds()) {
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
        renderer_.draw(cp_drawable_array_get_drawable(drawables, i), head_, moment, meter_);
    }
    cp_frame_end_submission(frame);
    return true;
}

void FrameLoop::move_world(cp_frame_timing_t timing) {
    const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
    const auto seconds =
        shown_at_ > 0.0 ? static_cast<float>(std::max(shown_at - shown_at_, 0.0)) : 0.0F;
    shown_at_ = shown_at;
    script_.advance(seconds);
    scripted_button_.advance(seconds, renderer_.menu_button());
    update_maps(seconds);
    menu_button_.update(renderer_.menu_button(), renderer_.small_map(), seconds);
    controls_.set_paused(menu_.is_open);
    change_land();
    travel(seconds);
    move_player(seconds);
    level_eyes(seconds);
    move_others(seconds);
    if (const auto* weather = connection_.take_weather()) {
        sky_.follow(*weather);
    }
    sky_.advance(seconds);
}

void FrameLoop::change_land() {
    if (const auto* land = land_.take()) {
        ground_.offer(*land);
    }
    const auto& in_room = head_.stance();
    if (!in_room) {
        return;
    }
    const auto place = walker_.room().to_world(*in_room);
    if (ground_.update(place.x, place.z)) {
        StartupLog::write("The server's land has arrived");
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
    }
}

void FrameLoop::update_maps(float seconds) {
    if (const auto& in_room = head_.stance()) {
        const auto place = walker_.room().to_world(*in_room);
        maps_.update(renderer_.small_map(), renderer_.menu_button(),
                     {.head = renderer_.head(),
                      .here = moved_by(whereabouts_.origin(), {place.x, 0, place.z}),
                      .yaw = place.yaw},
                     seconds);
    }
    const auto held = maps_.take_held();
    if (!held) {
        return;
    }
    if (!held->is_on_large_map) {
        maps_.open_large_map();
    } else {
        maps_.set_mark(held->is_on_mark ? std::nullopt : std::optional{held->place});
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
    }
    walker_.set_pace(ComfortSettings::pace());
    auto input = controls_.read(*in_room, seconds);
    if (whereabouts_.journey().is_under_way()) {
        input = {};
    }
    walker_.step(input, *in_room, seconds);
    edges_.follow(walker_.metres_per_second(), seconds);
    motion_.write(shown_at_, seconds, *in_room, controls_.body(), input, walker_.room(),
                  walker_.view_height());
}

void FrameLoop::level_eyes(float seconds) {
    const auto& neck = head_.neck_height();
    if (!neck) {
        return;
    }
    const bool is_moving = walker_.metres_per_second() > 0.0F || walker_.metres_up() > 0.0F;
    eye_level_.follow(NeckHeight::eyes_over(*neck), is_moving, seconds);
    if (const auto eyes = eye_level_.take_measured()) {
        StartupLog::write(std::format("The player's eyes are at {:.2f} m and the avatar's at {:.2f} m",
                                      *eyes, eye_level_.avatars_eyes()));
    }
}

void FrameLoop::move_others(float seconds) {
    if (const auto news = whereabouts_.take_news()) {
        others_.add(*news);
    }
    others_.advance(seconds);
}

}  // namespace vw::client
