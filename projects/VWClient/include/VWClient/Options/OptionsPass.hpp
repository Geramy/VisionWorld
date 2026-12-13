#pragma once

#include <VWClient/Options/OptionsLink.hpp>
#include <VWClient/Options/OptionsMoment.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::client {

/// Draws the options of a thing beside it, and tells where its rows are, so that a headset
/// can light up the one that the player looks at.
class OptionsPass {
public:
    /// `link` must outlive this.
    OptionsPass(const PipelineFactory& factory, id<MTLDevice> device, OptionsLink& link);

    /// In the space of the player's room; see FlatSpaces.
    void encode(id<MTLRenderCommandEncoder> encoder, const std::optional<OptionsMoment>& options);

    /// Calls `add(name, area)` for each row that is drawn. A row keeps its name from frame to
    /// frame; it is never 0.
    template <typename Add>
    void for_each_row(const std::optional<OptionsMoment>& options, const Add& add) const {
        constexpr std::uint64_t kMostRows = 256;
        if (!is_painted(options)) {
            return;
        }
        for (std::size_t i = 0; i < options->board.rows(); ++i) {
            add(options->number * kMostRows + i, area_of(options->board.row(i)));
        }
    }

private:
    [[nodiscard]] static VWGazeArea area_of(const Panel& panel);
    void take_picture();
    [[nodiscard]] bool is_painted(const std::optional<OptionsMoment>& options) const {
        return options && options->number == number_ && picture_ != nil;
    }

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    OptionsLink& link_;
    id<MTLTexture> picture_;
    std::uint32_t number_ = 0;
    std::uint32_t shown_ = 0;
};

}  // namespace vw::client
