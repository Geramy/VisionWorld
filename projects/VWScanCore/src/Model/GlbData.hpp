#pragma once

#include <VWScanCore/Model/ReadGlb.hpp>

#include <flatbuffers/flexbuffers.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace vw::scan {

/// Thrown inside the reader only; read_glb catches it.
struct GlbStop {
    GlbTrouble why;
};

/// The two parts of a .glb file, with every number checked before it is used as a place.
class GlbData {
public:
    GlbData(ByteView file, const GlbLimits& limits);

    /// One entry of a list at the top of the file, such as "nodes".
    [[nodiscard]] flexbuffers::Map entry(const char* list, std::size_t number) const;
    [[nodiscard]] std::size_t count(const char* list) const;
    [[nodiscard]] flexbuffers::Map root() const { return root_; }

    [[nodiscard]] std::vector<std::array<float, 3>> triples(std::size_t accessor) const;
    [[nodiscard]] std::vector<std::array<float, 2>> pairs(std::size_t accessor) const;
    [[nodiscard]] std::vector<std::uint32_t> corners(std::size_t accessor) const;
    /// Empty when the texture is not there.
    [[nodiscard]] ByteBuffer picture(flexbuffers::Reference texture) const;

private:
    struct Values {
        ByteView bytes;
        std::size_t stride = 0;
        std::size_t count = 0;
        std::size_t kind = 0;
    };

    [[nodiscard]] ByteView view(std::size_t number) const;
    [[nodiscard]] Values values(std::size_t accessor, std::string_view type, std::size_t parts) const;
    template <std::size_t Parts>
    [[nodiscard]] std::vector<std::array<float, Parts>> floats(std::size_t accessor,
                                                               std::string_view type) const;

    GlbLimits limits_;
    ByteView binary_;
    std::vector<std::uint8_t> tree_;
    flexbuffers::Map root_ = flexbuffers::Map::EmptyMap();
};

/// Nothing when it is missing; stops when it is no whole number from 0 upwards.
[[nodiscard]] std::optional<std::size_t> whole_number(flexbuffers::Reference value);
[[nodiscard]] std::size_t needed_number(flexbuffers::Reference value);

}  // namespace vw::scan
