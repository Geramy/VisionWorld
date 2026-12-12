#pragma once

#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>

#import <Metal/Metal.h>

#include <dispatch/dispatch.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace vw::client {

/// The symbols of the side buttons, each with the red dot that tells how much waits.
class ButtonPictures {
public:
    /// From the middle of a picture to its edge, in radii of the button, so that the dot
    /// fits.
    static constexpr float kHalfSide = 1.3F;

    explicit ButtonPictures(id<MTLDevice> device);

    /// Call once a frame. It paints anew when a number changed, on another thread.
    void update(std::span<const ButtonLook> buttons);

    /// One layer for each button. Nil until they have been painted.
    [[nodiscard]] id<MTLTexture> texture() const { return texture_; }
    [[nodiscard]] std::size_t count() const { return painted_; }

private:
    static constexpr std::size_t kPixels = 128;

    /// Red, green, blue and alpha of all pictures, multiplied by alpha.
    using Pixels = std::vector<std::uint8_t>;
    using News = LatestValue<std::shared_ptr<const Pixels>>;

    static std::shared_ptr<const Pixels> paint(const std::vector<ButtonLook>& buttons);
    void load(const Pixels& pixels);

    id<MTLDevice> device_;
    dispatch_queue_t painting_;
    /// The painting may still run when this is gone.
    std::shared_ptr<News> news_ = std::make_shared<News>();
    std::vector<std::uint32_t> counts_;
    id<MTLTexture> texture_;
    std::size_t painted_ = 0;
};

}  // namespace vw::client
