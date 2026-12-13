#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::avatar {

/// Says which pictures make a painted skin; see schemas/looks/SkinFile.fbs. A look names it.
struct SkinFile {
    /// Of all that are made now.
    static constexpr std::uint16_t kLayout = 1;
    /// The length of every such file.
    static constexpr std::uint32_t kBytes = 224;

    Sha256::Digest face{};
    Sha256::Digest head{};
    Sha256::Digest body{};
    /// Both or none.
    std::optional<Sha256::Digest> fine_face;
    std::optional<Sha256::Digest> fine_body;
    std::uint16_t layout = kLayout;

    /// All files that it names.
    [[nodiscard]] std::vector<Sha256::Digest> pages() const;

    [[nodiscard]] ByteBuffer to_bytes() const;
    /// Empty for what is no such file. It may come from anybody.
    [[nodiscard]] static std::optional<SkinFile> from_bytes(ByteView bytes);

    friend bool operator==(const SkinFile&, const SkinFile&) = default;
};

}  // namespace vw::avatar
