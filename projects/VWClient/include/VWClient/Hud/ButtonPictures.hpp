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

/// The symbols of round buttons, each with the red dot that tells how much waits, and with
/// its name below where they stand in a bar.
class ButtonPictures {
public:
    /// From the middle of a picture to its edge, in radii of the button, so that the dot
    /// and a name fit.
    static constexpr float kHalfSide = 1.95F;

    explicit ButtonPictures(id<MTLDevice> device);

    /// Call once a frame. It paints anew when a number changed, on another thread.
    void update(std::span<const ButtonLook> buttons, bool has_names);

    /// One layer for each button, and then the arrow. Nil until they have been painted.
    [[nodiscard]] id<MTLTexture> texture() const { return texture_; }
    [[nodiscard]] std::size_t count() const { return painted_; }
    [[nodiscard]] std::size_t arrow() const { return painted_; }

private:
    static constexpr std::size_t kPixels = 256;
    /// With the smaller copies, as in a SignPicture.
    static constexpr std::size_t kSizes = 5;

    struct Painted {
        std::size_t count = 0;
        /// Red, green, blue and alpha of all pictures, multiplied by alpha.
        std::vector<std::uint8_t> pixels;
    };
    using News = LatestValue<std::shared_ptr<const Painted>>;

    static std::shared_ptr<const Painted> paint(const std::vector<ButtonLook>& buttons,
                                                bool has_names);
    void load(const Painted& painted);

    id<MTLDevice> device_;
    dispatch_queue_t painting_;
    /// The painting may still run when this is gone.
    std::shared_ptr<News> news_ = std::make_shared<News>();
    std::vector<std::uint32_t> counts_;
    id<MTLTexture> texture_;
    std::size_t painted_ = 0;
};

}  // namespace vw::client
