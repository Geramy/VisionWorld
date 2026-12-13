#pragma once

#include <VWClientCore/Body/FormFile.hpp>

#include <array>
#include <cstring>

namespace vw::client {

/// Writes the smallest .vwform there can be: one slider that moves one point, as
/// tools/avatar/packing/form_file.py would, but every part can be changed first.
struct FormBytes {
    explicit FormBytes(const PersonFile& person) : print(fingerprint(person)) { colors[0] = {0.6F, 0.3F, 0.2F}; }

    std::uint32_t version = FormFile::kVersion;
    std::uint64_t print;
    std::array<avatar::Vector3, avatar::Skeleton::kSlots.size()> colors{};
    std::uint32_t slot = 0;
    float move_size = 0.1F;
    std::uint32_t slider = static_cast<std::uint32_t>(avatar::LookSlider::Belly);
    std::uint32_t is_high = 1;
    PersonFile::Range moves_of_slide{0, 1};
    std::array<avatar::Vector3, 3> bones{{{0.01F, 0.0F, 0.0F}, {-0.01F, 0.0F, 0.0F}, {}}};
    std::uint16_t step = 1;
    std::array<std::int16_t, 3> offset{0, 0, 32767};

    [[nodiscard]] std::vector<std::byte> bytes() const {
        std::vector<std::byte> out;
        append(out, std::array{'V', 'W', 'F', 'O', 'R', 'M', 'E', 'D'});
        append(out, version);
        append(out, print);
        append(out, std::array<std::uint32_t, 4>{static_cast<std::uint32_t>(colors.size()), 1, 1, 1});
        append(out, move_size);
        append(out, colors);
        append(out, slot);
        append(out, slider);
        append(out, is_high);
        append(out, moves_of_slide);
        append(out, bones);
        append(out, step);
        append(out, offset);
        return out;
    }

private:
    static std::uint64_t fingerprint(const PersonFile& person) {
        std::uint64_t value = 0xCBF2'9CE4'8422'2325U;
        for (const auto& point : person.points()) {
            std::array<std::uint32_t, sizeof(point) / 4> words;
            std::memcpy(words.data(), &point, sizeof(point));
            for (const auto word : words) {
                value = (value ^ word) * 0x100'0000'01B3U;
            }
        }
        return value;
    }
    template <typename T>
    static void append(std::vector<std::byte>& out, const T& value) {
        const auto* const first = reinterpret_cast<const std::byte*>(&value);
        out.insert(out.end(), first, first + sizeof(T));
    }
};

}  // namespace vw::client
