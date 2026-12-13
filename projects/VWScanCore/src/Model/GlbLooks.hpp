#pragma once

#include "GlbData.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>

namespace vw::scan {

/// The materials and pictures of a .glb file. Only those that something uses get into the model.
class GlbLooks {
public:
    /// Where a point of the surface is in the picture.
    struct Places {
        /// The list of the mesh that tells it.
        std::string list = "TEXCOORD_0";
        std::array<float, 2> offset{};
        std::array<float, 2> scale{1.0F, 1.0F};
        float turn = 0.0F;

        [[nodiscard]] std::array<float, 2> of(const std::array<float, 2>& point) const;
        bool operator==(const Places&) const = default;
    };
    struct Look {
        /// In the model.
        std::size_t material = 0;
        Places places;
    };

    /// Both must outlive this.
    GlbLooks(const GlbData& data, Model& model) : data_(data), model_(model) {}

    /// Of one part of a mesh; nothing for one without a material.
    [[nodiscard]] const Look& look_of(std::optional<std::size_t> material);

private:
    [[nodiscard]] Look make(std::size_t material);
    /// Nothing when it is not in the file or cannot be read.
    [[nodiscard]] std::optional<std::uint32_t> picture(flexbuffers::Reference texture);
    [[nodiscard]] std::optional<std::uint32_t> read(std::size_t image);

    const GlbData& data_;
    Model& model_;
    std::map<std::optional<std::size_t>, Look> looks_;
    /// By the number of the image in the file.
    std::map<std::size_t, std::optional<std::uint32_t>> pictures_;
};

}  // namespace vw::scan
