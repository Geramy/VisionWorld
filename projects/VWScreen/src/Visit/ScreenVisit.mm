#include <VWScreen/Visit/ScreenVisit.hpp>

#include <VWClientCore/Touch/ScreenLayout.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {

ScreenVisit::ScreenVisit(id<MTLDevice> device, id<MTLLibrary> shaders, Visit& visit,
                         const MenuLink& menu, ScreenEvents& events)
    : events_(events),
      connection_(visit.door, visit.name, visit.report, visit.travels, visit.friends, visit.chat,
                  visit.looks, visit.inventory, visit.rights, visit.files,
                  visit.away, visit.companion_wish, visit.scripts),
      queue_([device newCommandQueue]),
      pipelines_(device, shaders, ScreenPicture::kFormats),
      world_(pipelines_, device, *visit.sign, visit.options->link()),
      picture_(device),
      body_(visit.hands),
      play_(body_, visit.hands, *visit.eye_level, connection_, visit.land->land(), menu,
            visit.options->link(), *visit.previews, device),
      passes_(device) {}

id<MTLCommandBuffer> ScreenVisit::encode(id<MTLTexture> color, double shown_at) {
    move_world(shown_at);
    const auto& eye = body_.eye();
    if (laid_out_ != eye.screen()) {
        laid_out_ = eye.screen();
        const auto [layout, frame] = ScreenLayout::of(eye);
        world_.hud().lay_out(layout, frame);
    }
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    world_.begin_frame(commands);
    auto picture = picture_.into(color, eye, shown_at);
    passes_.begin_frame();
    picture.stamps = passes_.stamps(PassTimes::Pass::World);
    world_.draw(commands, picture, ScreenPicture::room_from(eye.pose()), play_.moment());
    return commands;
}

void ScreenVisit::finish(id<MTLCommandBuffer> commands, std::size_t pixels, double shown_at) {
    smoothness_.watch(commands, {.deadline = shown_at, .shown_at = shown_at, .pixels = pixels});
    passes_.watch(commands, smoothness_.chip_times());
    [commands commit];
    smoothness_.add(shown_at, play_.people().size());
    play_.tell_server();
}

void ScreenVisit::move_world(double shown_at) {
    const auto before = std::exchange(shown_at_, shown_at);
    const auto seconds = before > 0.0 ? static_cast<float>(std::max(shown_at - before, 0.0)) : 0.0F;
    play_.controller_before_motion(world_);
    const auto& options = play_.options();
    body_.hear(events_.take(),
               {.small_map = world_.small_map(),
                .buttons = world_.side_buttons(),
                .large_map = play_.large_map(),
                .options = options ? &options->board : nullptr,
                .is_on_preview = [&](const Ray& look) { return play_.preview().is_at(look); }},
               shown_at, seconds);
    play_.advance(seconds, world_);
}

}  // namespace vw::client
