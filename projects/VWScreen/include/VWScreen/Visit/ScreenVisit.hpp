#pragma once

#include <VWClient/App/Visit.hpp>
#include <VWClient/Debug/PassTimes.hpp>
#include <VWClient/Debug/SmoothnessLog.hpp>
#include <VWClient/Play/WorldPlay.hpp>
#include <VWClient/Render/WorldPasses.hpp>
#include <VWScreen/Input/ScreenEvents.hpp>
#include <VWClient/View/ScreenPicture.hpp>
#include <VWScreen/Visit/ScreenBody.hpp>

namespace vw::client {

/// One visit to the world on a screen, frame by frame. For the drawing thread.
class ScreenVisit {
public:
    /// `menu` and `events` must outlive this.
    ScreenVisit(id<MTLDevice> device, id<MTLLibrary> shaders, Visit& visit, const MenuLink& menu,
                ScreenEvents& events);

    /// Moves the world on to `shown_at`, in seconds, and draws it. `present` is called with the
    /// commands before they start.
    template <typename Present>
    void draw(id<MTLTexture> color, double shown_at, const Present& present) {
        id<MTLCommandBuffer> commands = encode(color, shown_at);
        present(commands);
        finish(commands, color.width * color.height, shown_at);
    }

    [[nodiscard]] const ScreenBody& body() const { return body_; }
    [[nodiscard]] const WorldPlay<ScreenBody>& play() const { return play_; }

private:
    [[nodiscard]] id<MTLCommandBuffer> encode(id<MTLTexture> color, double shown_at);
    void finish(id<MTLCommandBuffer> commands, std::size_t pixels, double shown_at);
    void move_world(double shown_at);

    ScreenEvents& events_;
    WorldConnection connection_;
    id<MTLCommandQueue> queue_;
    PipelineFactory pipelines_;
    WorldPasses world_;
    ScreenPicture picture_;
    ScreenBody body_;
    WorldPlay<ScreenBody> play_;
    SmoothnessLog smoothness_;
    PassTimes passes_;
    ScreenShape laid_out_{};
    double shown_at_ = 0.0;
};

}  // namespace vw::client
