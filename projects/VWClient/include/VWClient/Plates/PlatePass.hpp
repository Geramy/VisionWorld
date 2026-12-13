#pragma once

#include <VWClient/Plates/PlateInk.hpp>
#include <VWClient/Plates/PlateSight.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Names/NameShelf.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace vw::client {

/// Draws plates with text that face the viewer. Each text is written once, and its picture
/// stays for as long as somebody near needs it.
class PlatePass {
public:
    struct Supply {
        Paper paper;
        std::size_t most_plates;
        /// More than plates, to keep those that come and go at the edge of sight.
        std::size_t pictures;
        /// Whether other plates fade behind these.
        bool covers_others;
    };

    /// A text that has been written.
    struct Written {
        std::size_t picture = 0;
        simd_float2 used{};
    };

    /// Where a plate hangs.
    struct Place {
        /// The middle of the lower edge.
        simd_float3 bottom;
        /// Of a plate with one line.
        float line_metres;
        float opacity;
        /// Of its rim, from 0 to 1.
        float glow = 0.0F;
    };

    PlatePass(const PipelineFactory& factory, id<MTLDevice> device, const Supply& supply);

    void begin_frame();
    [[nodiscard]] bool is_full() const { return plates_.size() == supply_.most_plates; }

    /// Empty until it is written, which begins when it comes near the view.
    [[nodiscard]] std::optional<Written> find(const std::string& text, const Place& place,
                                              const PlateSight& sight);
    /// Half the width, and the whole height.
    [[nodiscard]] simd_float2 size_of(const Written& written, float line_metres) const;
    /// Call it for the nearest first. Fades the plate behind what covers it.
    void add(const Written& written, const Place& place, const PlateSight& sight);

    void encode(id<MTLRenderCommandEncoder> encoder, std::size_t slot);

private:
    [[nodiscard]] std::size_t bytes_per_frame() const { return supply_.most_plates * sizeof(VWPlate); }

    Supply supply_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    id<MTLBuffer> buffer_;
    PlateInk ink_;
    NameShelf shelf_;
    std::vector<VWPlate> plates_;
};

}  // namespace vw::client
