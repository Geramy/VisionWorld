#pragma once

#include <VWScanCore/Model/IModelReader.hpp>

#include <flatbuffers/flexbuffers.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::scan {

/// The two parts of a .glb file: what describes it, and the bytes that it speaks of. Every
/// number is checked before it is used as a place.
class GlbData {
public:
    /// `file` must outlive this.
    GlbData(ByteView file, const ModelLimits& limits);

    /// One entry of a list at the top of the file, such as "nodes".
    [[nodiscard]] flexbuffers::Map entry(const char* list, std::size_t number) const;
    [[nodiscard]] std::size_t count(const char* list) const;
    [[nodiscard]] flexbuffers::Map root() const { return root_; }
    [[nodiscard]] const ModelLimits& limits() const { return limits_; }

    /// The bytes of one of the "bufferViews".
    [[nodiscard]] ByteView view(std::size_t number) const;

    /// Cuts `length` bytes from the front and stops when there are fewer.
    static ByteView take(ByteView& rest, std::size_t length);

private:
    void check_extensions() const;

    ModelLimits limits_;
    ByteView binary_;
    std::vector<std::uint8_t> tree_;
    flexbuffers::Map root_ = flexbuffers::Map::EmptyMap();
};

}  // namespace vw::scan
