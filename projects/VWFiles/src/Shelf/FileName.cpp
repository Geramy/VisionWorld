#include <VWFiles/Shelf/FileName.hpp>

#include <cstddef>

namespace vw::files {
namespace {

constexpr std::string_view kDigits = "0123456789abcdef";

}  // namespace

std::string FileName::of(const FileHash& hash) {
    std::string name;
    name.reserve(hash.size() * 2);
    for (const auto byte : hash) {
        name += kDigits[byte >> 4U];
        name += kDigits[byte & 15U];
    }
    return name;
}

std::optional<FileHash> FileName::read(std::string_view name) {
    FileHash hash{};
    if (name.size() != hash.size() * 2) {
        return std::nullopt;
    }
    for (std::size_t i = 0; i < name.size(); ++i) {
        const auto digit = static_cast<unsigned>(kDigits.find(name[i]));
        if (digit >= kDigits.size()) {
            return std::nullopt;
        }
        hash[i / 2] = static_cast<std::uint8_t>(unsigned{hash[i / 2]} << 4U | digit);
    }
    return hash;
}

}  // namespace vw::files
