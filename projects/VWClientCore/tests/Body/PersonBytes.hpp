#pragma once

#include <VWClientCore/Body/PersonFile.hpp>

#include <array>
#include <cstring>
#include <string_view>

namespace vw::client {

/// Writes the smallest person there can be, with one triangle: what
/// tools/avatar/pack_people.py would write, but every part can be changed first.
struct PersonBytes {
    std::uint32_t version = PersonFile::kVersion;
    std::uint32_t bones = 65;
    avatar::Vector3 low{-1.0F, 0.0F, -1.0F};
    avatar::Vector3 size{2.0F, 2.0F, 2.0F};
    float move_size = 0.05F;
    BodyShape::Places places = standing();
    std::string_view color = "0123456789abcdef";
    std::string_view slope{};
    float roughness = 0.8F;
    std::uint32_t kind = 1;
    std::uint32_t piece = 1;
    /// The colors of more surfaces of the same kind, which belong to no piece.
    std::vector<std::string_view> more_colors{};
    std::vector<PersonFile::Piece> pieces{{.dye_count = 2, .dyes = {{{1, 1, 1}, {0.2F, 0.4F, 1.5F}}}}};
    PersonFile::Level level{.points = {0, 3}, .first_start = 0, .moved_count = 1,
                            .solid = {0, 3}, .cut = {3, 0}, .soft = {3, 0}};
    std::vector<PersonFile::Point> points = std::vector(3, plain_point());
    std::vector<std::uint32_t> starts{0, 1};
    std::vector<PersonFile::Move> moves{{.offset = {100, 0, 0}, .shape = 3}};
    std::vector<std::uint16_t> indices{0, 1, 2};

    [[nodiscard]] std::vector<std::byte> bytes() const {
        std::vector<std::byte> out;
        append(out, std::array{'V', 'W', 'P', 'E', 'R', 'S', 'O', 'N'});
        for (const auto number : {std::size_t{version}, std::size_t{bones}, 1 + more_colors.size(), std::size_t{1},
                                  points.size(), starts.size(), moves.size(), indices.size(),
                                  pieces.size()}) {
            append(out, static_cast<std::uint32_t>(number));
        }
        append(out, low);
        append(out, size);
        append(out, move_size);
        append(out, places);
        append(out, padded(color));
        append(out, padded(slope));
        append(out, roughness);
        append(out, kind);
        append(out, piece);
        for (const auto more : more_colors) {
            append(out, padded(more));
            append(out, padded(slope));
            append(out, roughness);
            append(out, kind);
            append(out, std::uint32_t{0});
        }
        append_all(out, pieces);
        append(out, level);
        append_all(out, points);
        append_all(out, starts);
        append_all(out, moves);
        append_all(out, indices);
        return out;
    }

private:
    static PersonFile::Point plain_point() {
        PersonFile::Point point{};
        point.weights = {200, 55, 0, 0};
        return point;
    }

    static BodyShape::Places standing() {
        BodyShape::Places places;
        for (std::size_t i = 0; i < places.size(); ++i) {
            places[i] = BodyShape{}.place(avatar::Skeleton::kBones.id_at(i));
        }
        return places;
    }
    static std::array<char, 16> padded(std::string_view text) {
        std::array<char, 16> letters{};
        std::ranges::copy(text.substr(0, letters.size()), letters.begin());
        return letters;
    }
    template <typename T>
    static void append(std::vector<std::byte>& out, const T& value) {
        const auto* const first = reinterpret_cast<const std::byte*>(&value);
        out.insert(out.end(), first, first + sizeof(T));
    }
    template <typename T>
    static void append_all(std::vector<std::byte>& out, const std::vector<T>& values) {
        for (const auto& value : values) {
            append(out, value);
        }
    }
};

}  // namespace vw::client
