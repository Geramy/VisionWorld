#include <VWScanCore/Model/PictureSize.hpp>

#include <algorithm>
#include <array>

namespace vw::scan {
namespace {

std::uint32_t number_at(ByteView bytes, std::size_t at, std::size_t length) {
    std::uint32_t number = 0;
    for (const std::byte byte : bytes.subspan(at, length)) {
        number = number << 8U | std::to_integer<std::uint32_t>(byte);
    }
    return number;
}

std::optional<PictureSize> checked(PictureSize size) {
    return size.width > 0 && size.height > 0 ? std::optional{size} : std::nullopt;
}

std::optional<PictureSize> png_size(ByteView file) {
    constexpr std::uint32_t kHeadPart = 0x49484452;
    if (file.size() < 24 || number_at(file, 12, 4) != kHeadPart) {
        return std::nullopt;
    }
    return checked({number_at(file, 16, 4), number_at(file, 20, 4)});
}

/// The marks of the parts that begin a picture. C4, C8 and CC lie between them and mean others.
bool begins_picture(std::uint32_t mark) {
    return mark >= 0xC0 && mark <= 0xCF && mark != 0xC4 && mark != 0xC8 && mark != 0xCC;
}

std::optional<PictureSize> jpeg_size(ByteView file) {
    std::size_t at = 2;
    while (at + 4 <= file.size()) {
        if (number_at(file, at, 1) != 0xFF) {
            return std::nullopt;
        }
        const std::uint32_t mark = number_at(file, at + 1, 1);
        if (mark == 0xFF) {
            ++at;
            continue;
        }
        const std::size_t length = number_at(file, at + 2, 2);
        if (begins_picture(mark)) {
            return length >= 7 && at + 9 <= file.size()
                       ? checked({number_at(file, at + 7, 2), number_at(file, at + 5, 2)})
                       : std::nullopt;
        }
        if (length < 2) {
            return std::nullopt;
        }
        at += 2 + length;
    }
    return std::nullopt;
}

}  // namespace

std::optional<PictureSize> picture_size(ByteView file) {
    constexpr std::array kPng{std::byte{0x89}, std::byte{'P'},  std::byte{'N'},  std::byte{'G'},
                              std::byte{0x0D}, std::byte{0x0A}, std::byte{0x1A}, std::byte{0x0A}};
    constexpr std::array kJpeg{std::byte{0xFF}, std::byte{0xD8}};
    if (file.size() >= kPng.size() && std::ranges::equal(file.first(kPng.size()), kPng)) {
        return png_size(file);
    }
    if (file.size() >= kJpeg.size() && std::ranges::equal(file.first(kJpeg.size()), kJpeg)) {
        return jpeg_size(file);
    }
    return std::nullopt;
}

}  // namespace vw::scan
