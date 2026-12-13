#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <cstdint>
#include <cstring>
#include <span>
#include <string>

namespace vw::scan {

inline ByteBuffer glb_of(std::string text, ByteBuffer binary) {
    text.resize((text.size() + 3) / 4 * 4, ' ');
    binary.resize((binary.size() + 3) / 4 * 4);
    ByteBuffer file;
    const auto put = [&](std::uint32_t word) {
        const auto bytes = std::as_bytes(std::span{&word, 1});
        file.insert(file.end(), bytes.begin(), bytes.end());
    };
    put(0x46546C67);
    put(2);
    put(static_cast<std::uint32_t>(28 + text.size() + binary.size()));
    put(static_cast<std::uint32_t>(text.size()));
    put(0x4E4F534A);
    const auto bytes = std::as_bytes(std::span{text});
    file.insert(file.end(), bytes.begin(), bytes.end());
    put(static_cast<std::uint32_t>(binary.size()));
    put(0x004E4942);
    file.insert(file.end(), binary.begin(), binary.end());
    return file;
}

/// Replaces one piece of text, as a tool of a stranger may have written it.
inline ByteBuffer with_text(const ByteBuffer& file, const std::string& from, const std::string& to) {
    std::uint32_t length = 0;
    std::memcpy(&length, file.data() + 12, sizeof length);
    std::string text(reinterpret_cast<const char*>(file.data() + 20), length);
    const std::size_t at = text.find(from);
    if (at == std::string::npos) {
        return {};
    }
    text.replace(at, from.size(), to);
    return glb_of(text, {file.begin() + 28 + length, file.end()});
}

}  // namespace vw::scan
