#include <VWClient/Render/FrameLoop.hpp>

#include <algorithm>

namespace vw::client {

FrameLoop::FrameLoop(cp_layer_renderer_t layer, HandReader& hands, WorldConnection& connection)
    : layer_(layer),
      renderer_(layer, cp_layer_renderer_get_device(layer)),
      controls_(hands),
      connection_(connection) {}

void FrameLoop::run() {
    for (;;) {
        switch (cp_layer_renderer_get_state(layer_)) {
            case cp_layer_renderer_state_paused:
                cp_layer_renderer_wait_until_running(layer_);
                break;
            case cp_layer_renderer_state_running:
                @autoreleasepool {
                    run_frame();
                }
                break;
            case cp_layer_renderer_state_invalidated:
                return;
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

    cp_frame_start_update(frame);
    move_world(timing);
    cp_frame_end_update(frame);

    // Waiting here means the head position is read as late as possible.
    cp_time_wait_until(cp_frame_timing_get_optimal_input_time(timing));

    cp_frame_start_submission(frame);
    const auto drawables = cp_frame_query_drawables(frame);
    const WorldMoment moment{walker_.room(), walker_.metres_per_second(), others_.poses(),
                             CloudView::of(sky_, origin_)};
    for (std::size_t i = 0; i < cp_drawable_array_get_count(drawables); ++i) {
        renderer_.draw(cp_drawable_array_get_drawable(drawables, i), head_, moment);
    }
    cp_frame_end_submission(frame);

    if (const auto& stance = head_.stance()) {
        connection_.player_stands(walker_.room().to_world(*stance));
    }
}

void FrameLoop::move_world(cp_frame_timing_t timing) {
    const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
    const auto seconds =
        shown_at_ > 0.0 ? static_cast<float>(std::max(shown_at - shown_at_, 0.0)) : 0.0F;
    shown_at_ = shown_at;
    move_player(seconds);
    move_others(seconds);
    sky_.advance(seconds);
}

void FrameLoop::move_player(float seconds) {
    const auto& in_room = head_.stance();
    if (!in_room) {
        return;
    }
    if (const auto* place = connection_.take_correction()) {
        NSLog(@"The server moved the player back to %.1f, %.1f", place->x(), place->z());
        walker_.put_at(*in_room, place->x(), place->z());
    }
    walker_.step(controls_.read(in_room->yaw, seconds), *in_room, seconds);
}

void FrameLoop::move_others(float seconds) {
    if (const auto* snapshot = connection_.take_avatars()) {
        others_.add(*snapshot);
        const bool is_from_server = snapshot->tick_rate_hz > 0;
        if (is_from_server) {
            origin_ = snapshot->origin;
        }
    }
    others_.advance(seconds);
}

}  // namespace vw::client
