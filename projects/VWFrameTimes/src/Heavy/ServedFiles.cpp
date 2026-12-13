#include <VWFrameTimes/Heavy/ServedFiles.hpp>

#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWShared/Avatar/SkinFile.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <random>
#include <utility>

namespace vw::frame_times {

Sha256::Digest ServedFiles::add(ByteBuffer bytes) {
    const auto name = Sha256::of(bytes);
    files_[name] = std::make_shared<const ByteBuffer>(std::move(bytes));
    return name;
}

Sha256::Digest ServedFiles::add_page(std::size_t size, std::uint32_t color) {
    // A block of ASTC that has one colour: eight bytes that say so, and four amounts of 16 bits.
    constexpr std::size_t kBlockBytes = 16;
    constexpr std::array<std::uint8_t, 8> kOneColor{0xFC, 0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    std::minstd_rand random{color + 1};
    std::uniform_int_distribution<std::int32_t> shade{-24, 24};
    ByteBuffer page;
    page.reserve(size);
    while (page.size() + kBlockBytes <= size) {
        for (const auto byte : kOneColor) {
            page.push_back(static_cast<std::byte>(byte));
        }
        const auto lighter = shade(random);
        for (const auto shift : {16U, 8U, 0U}) {
            const auto amount = std::clamp(static_cast<std::int32_t>(color >> shift & 0xFFU) + lighter, 0, 255);
            page.insert(page.end(), 2, static_cast<std::byte>(amount));
        }
        page.insert(page.end(), 2, std::byte{0xFF});
    }
    page.resize(size);
    return add(std::move(page));
}

Sha256::Digest ServedFiles::add_skin(std::uint32_t color) {
    const auto usual = [&](std::uint32_t part) {
        return add_page(scan::ModelFile::page_bytes(scan::ModelFile::kFineSide / 2), color + part);
    };
    const auto fine = [&](std::uint32_t part) {
        return add_page(scan::ModelFile::fine_page_bytes(scan::ModelFile::kFineSide), color + part);
    };
    const avatar::SkinFile skin{.face = usual(0), .head = usual(1), .body = usual(2), .fine_face = fine(3), .fine_body = fine(4)};
    return add(skin.to_bytes());
}

bool ServedFiles::serve(client::FileLink& link) const {
    bool has_served = false;
    while (const auto wanted = link.next_to_fetch()) {
        const auto found = files_.find(wanted->hash);
        link.settle({wanted->hash, found == files_.end() ? nullptr : found->second});
        has_served = true;
    }
    return has_served;
}

}  // namespace vw::frame_times
