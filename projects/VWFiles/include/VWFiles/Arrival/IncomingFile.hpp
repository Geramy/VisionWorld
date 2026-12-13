#pragma once

#include <VWFiles/Shelf/FileName.hpp>
#include <VWShared/Core/Bytes.hpp>

#include <cstdint>
#include <optional>

namespace vw::files {

/// A file that comes in pieces, one after the other, from someone who may lie about it.
class IncomingFile {
public:
    /// Takes no memory for what has only been promised.
    IncomingFile(const FileHash& hash, std::uint32_t size) : hash_(hash), size_(size) {}

    /// False when the piece is not the next one or is more than was promised. The sender then
    /// has to begin again.
    [[nodiscard]] bool add(std::uint32_t from, ByteView piece);

    [[nodiscard]] bool is_complete() const { return content_.size() == size_; }
    /// Empty when it is not the file that was promised.
    [[nodiscard]] std::optional<ByteBuffer> take() &&;

    [[nodiscard]] const FileHash& hash() const { return hash_; }
    [[nodiscard]] std::uint32_t size() const { return size_; }
    [[nodiscard]] std::uint32_t arrived() const { return static_cast<std::uint32_t>(content_.size()); }

private:
    FileHash hash_;
    std::uint32_t size_;
    ByteBuffer content_;
};

}  // namespace vw::files
