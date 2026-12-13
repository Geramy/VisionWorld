#pragma once

#include <VWFrameTimes/Shaders/PipelineBook.hpp>
#include <VWFrameTimes/Shaders/Replay.hpp>

#import <Metal/Metal.h>

#include <functional>
#include <string>
#include <vector>

namespace vw::frame_times {

/// Says what every shader costs: alone for a million pixels and a million corners, and its share of a
/// picture. Open the PipelineBook and the CommandRecorder before anything of the app is made.
class ShaderTimes {
public:
    struct Row {
        std::string view;
        std::string shader;
        std::size_t draws = 0;
        /// Corners of triangles, or points of a kernel, in one picture.
        std::size_t corners = 0;
        /// Of both eyes together.
        double seen_pixels = 0.0;
        double covered_pixels = 0.0;
        /// Milliseconds: the middle of the faster half of all turns, and how far that half is spread.
        double for_million_pixels = 0.0;
        /// With one even color for each, which is the least that so many pixels can cost.
        double for_million_even = 0.0;
        double for_million_corners = 0.0;
        double spread = 0.0;
        /// Milliseconds by which one whole picture gets shorter with one even color in its place, and without it.
        double look = 0.0;
        double without = 0.0;
        double whole = 0.0;
    };

    explicit ShaderTimes(id<MTLDevice> device);

    /// What every pipeline of one recorded picture costs.
    [[nodiscard]] std::vector<Row> measure(const std::string& view, const Replay& picture, int turns) const;
    /// Only the first of those rows: the whole picture, and what it costs with one even color for every pixel.
    [[nodiscard]] Row measure_whole(const std::string& view, const Replay& picture, int turns) const;

private:
    using Encode = std::function<void(id<MTLCommandBuffer>)>;

    [[nodiscard]] double pixels(const Encode& encode) const;
    /// One list of times for each of `pictures`, which take turns.
    [[nodiscard]] std::vector<std::vector<double>> race(const std::vector<Encode>& pictures, int turns, int in_a_row) const;

    id<MTLCommandQueue> queue_;
    id<MTLBuffer> count_;
};

}  // namespace vw::frame_times
