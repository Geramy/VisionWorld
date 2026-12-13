#include <VWClient/Render/FrameLoop.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#include <algorithm>

namespace vw::client {

/// It lives on the stack of its thread, so whatever is large in it belongs elsewhere.
static_assert(sizeof(FrameLoop) < 128 * 1024);

FrameLoop::FrameLoop(cp_layer_renderer_t layer, HandReader& hands, EyeLevel& eye_level,
                     WorldConnection& connection, const nature::LandGenerator& land,
                     SignNews& sign, const MenuLink& menu, OptionsLink& options,
                     PreviewLink& previews, MeterNews& meter)
    : layer_(layer),
      voice_(*menu.voice),
      body_(hands),
      renderer_(layer, cp_layer_renderer_get_device(layer), sign, options),
      play_(body_, hands, eye_level, connection, land, menu, options, previews,
            cp_layer_renderer_get_device(layer)),
      own_body_(body_.controls().hand_tracker(), *menu.dressing_room),
      scripts_(hands, body_.head()),
      watchers_(meter),
      motion_(hands),
      pinch_log_(hands) {}

bool FrameLoop::run() {
    for (;;) {
        state_.note(cp_layer_renderer_get_state(layer_), body_.stance().has_value());
        switch (cp_layer_renderer_get_state(layer_)) {
            case cp_layer_renderer_state_paused:
                voice_.has_left = true;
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

    sharpness_.follow(layer_);
    watchers_.meter.start_work();
    watchers_.stages.begin();
    cp_frame_start_update(frame);
    move_world(timing);
    cp_frame_end_update(frame);
    watchers_.stages.end(FrameStage::Moving);
    watchers_.meter.stop_work();

    cp_time_wait_until(watchers_.start.start_of(timing));

    watchers_.meter.start_work();
    watchers_.stages.begin();
    const bool was_drawn = draw(frame);
    watchers_.meter.stop_work();
    if (!was_drawn) {
        return;
    }
    watchers_.end_frame(timing, play_.people().size());
    if (!has_drawn_) {
        has_drawn_ = true;
        StartupLog::write("Drew the first frame");
    }

    play_.tell_server();
    play_.tell_server(own_body_.shared());
}

bool FrameLoop::draw(cp_frame_t frame) {
    auto moment = play_.moment();
    if (!watchers_.details.has_time()) {
        moment.parts = moment.parts.without(FramePart::FineDetails);
    }
    watchers_.meter.apply_to(moment);
    cp_frame_start_submission(frame);
    const auto drawables = cp_frame_query_drawables(frame);
    const auto count = cp_drawable_array_get_count(drawables);
    watchers_.stages.end(FrameStage::Waiting);
    if (count == 0) {
        // The frame is gone. Even ending its submission would crash.
        return false;
    }
    for (std::size_t i = 0; i < count; ++i) {
        renderer_.draw(cp_drawable_array_get_drawable(drawables, i), body_.head(), own_body_, moment,
                       watchers_);
    }
    cp_frame_end_submission(frame);
    watchers_.stages.end(FrameStage::HandingOver);
    return true;
}

void FrameLoop::move_world(cp_frame_timing_t timing) {
    const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));
    const auto seconds =
        shown_at_ > 0.0 ? static_cast<float>(std::max(shown_at - shown_at_, 0.0)) : 0.0F;
    shown_at_ = shown_at;
    const auto& seen = renderer_.world();
    scripts_.advance(seconds, {seen.small_map(), seen.side_buttons(), play_.large_map(), seen.head(),
                               play_.options(), play_.people(), play_.seen_room()});
    body_.controls().notice_absence(shown_at_);
    play_.advance(seconds, seen);
    pinch_log_.watch(seen.head(), seen.side_buttons(), play_.buttons(), play_.walk_facts(), seconds);
    own_body_.belongs_to(play_.me());
    own_body_.advance(play_.walker().walks_towards(), play_.usual_eyes(), play_.eye_lift(), seconds);
    if (const auto& stance = body_.stance()) {
        const auto& walker = play_.walker();
        motion_.write(shown_at_, seconds, *stance, body_.controls().body(), play_.input(),
                      walker.room(), walker.view_height());
    }
}

}  // namespace vw::client
