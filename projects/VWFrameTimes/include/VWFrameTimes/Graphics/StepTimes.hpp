#pragma once

#include <VWClient/Performance/RoutePicture.hpp>
#include <VWClientCore/Graphics/GraphicsChoice.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace vw::frame_times {

/// Measures what each step of the page Graphics costs, and how much of the picture it changes.
class StepTimes {
public:
    StepTimes(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size)
        : queue_([device newCommandQueue]), library_(library), resources_(resources), size_(size) {}

    /// Draws the steps in turns, so that whatever else the Mac does disturbs all of them alike.
    /// Saves a picture of each in `folder` unless that is nil.
    [[nodiscard]] std::string run(int turns, NSURL* folder) const;

private:
    struct Entry {
        /// Its own, as people who go on moving would differ from step to step.
        std::unique_ptr<client::RoutePicture> picture;
        double shown_at = 0.0;
        std::vector<double> milliseconds{};
        std::vector<std::uint8_t> pixels{};
        std::size_t triangles = 0;
        double megabytes = 0.0;
    };

    [[nodiscard]] std::string compare(client::GraphicsKind kind, const char* name, const client::RouteStop& stop,
                                      int turns, NSURL* folder) const;
    [[nodiscard]] Entry look_at(const client::GraphicsChoice& choice, const client::RouteStop& stop, NSURL* file) const;
    void time(Entry& entry, const client::RouteStop& stop) const;

    id<MTLCommandQueue> queue_;
    id<MTLLibrary> library_;
    NSURL* resources_;
    client::RoutePicture::Size size_;
};

}  // namespace vw::frame_times
