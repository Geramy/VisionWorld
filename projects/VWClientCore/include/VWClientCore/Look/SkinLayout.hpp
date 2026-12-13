#pragma once

#include <VWClientCore/Body/PersonFile.hpp>

#include <cstddef>
#include <vector>

namespace vw::client {

/// Where each piece of a whole skin lies in the pictures of somebody. Everybody has the same
/// whole skin: that of MakeHuman, so one painted skin fits all. The packer cuts it into pictures
/// for the face, the rest of the head and the body, and shrinks it for the simpler levels.
struct SkinLayout {
    /// As shares of a picture, from its upper left corner.
    struct Area {
        float left;
        float top;
        float right;
        float bottom;

        friend bool operator==(const Area&, const Area&) = default;
    };
    /// The cuts that painted skins are kept in, whoever wears them; see avatar::SkinFile.
    static constexpr Area kFace{194 / 256.0F, 92 / 256.0F, 249 / 256.0F, 173 / 256.0F};
    static constexpr Area kHead{2 / 256.0F, 5 / 256.0F, 256 / 256.0F, 254 / 256.0F};
    static constexpr Area kBody{1 / 256.0F, 7 / 256.0F, 197 / 256.0F, 255 / 256.0F};

    /// The finest level has one picture for each of these. The simpler ones have all in one.
    enum class Part { Head, Body, Face, Far };
    struct Piece {
        Part part;
        /// Whose color picture it is; see PersonFile::surfaces().
        std::size_t surface;
        Area in_skin;
        Area in_picture;
    };

    /// Those of the finest level first, with the face as the last of them. Empty for somebody
    /// whose skin is not such a one.
    [[nodiscard]] static std::vector<Piece> of(const PersonFile& file);
};

}  // namespace vw::client
