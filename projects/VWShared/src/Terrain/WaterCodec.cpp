#include <VWShared/Terrain/WaterCodec.hpp>

#include <VWShared/Terrain/BitReader.hpp>
#include <VWShared/Terrain/BitWriter.hpp>
#include <VWShared/Terrain/RiceCode.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <cstdint>
#include <span>
#include <utility>
#include <vector>

namespace vw {
namespace {

constexpr auto kNone = WaterSheet::kNone;
constexpr auto kHighest = TerrainChunk::kMaxHeightCentimetres;
constexpr std::uint32_t kLargestError = 4U * kHighest;

/// The level that is known nearest to `index`, so that the next error is small.
class Neighbour {
public:
    explicit Neighbour(std::size_t side) : side_(side) {}

    [[nodiscard]] std::int32_t guess(std::span<const std::int32_t> levels, std::size_t index) const {
        if (index % side_ != 0 && levels[index - 1] != kNone) {
            return levels[index - 1];
        }
        return index >= side_ && levels[index - side_] != kNone ? levels[index - side_] : last_;
    }
    void remember(std::int32_t level) { last_ = level; }

private:
    std::size_t side_;
    std::int32_t last_ = 0;
};

/// How many levels are missing, how many are there, and so on in turn.
std::vector<std::uint32_t> stretches_of(std::span<const std::int32_t> levels) {
    std::vector<std::uint32_t> stretches;
    auto is_wet = false;
    std::uint32_t length = 0;
    for (const auto level : levels) {
        if ((level != kNone) != is_wet) {
            stretches.push_back(std::exchange(length, 0));
            is_wet = !is_wet;
        }
        ++length;
    }
    stretches.push_back(length);
    return stretches;
}

/// Levels of 0 where there is water. Empty when the bytes are no such sheet.
std::optional<std::vector<std::int32_t>> read_stretches(BitReader& reader, std::size_t count) {
    const auto code = RiceCode::read_start(reader);
    std::vector<std::int32_t> levels;
    levels.reserve(count);
    for (auto is_wet = false; code && levels.size() < count; is_wet = !is_wet) {
        const auto left = count - levels.size();
        const auto length = code->read(reader, static_cast<std::uint32_t>(left));
        // Only the first stretch can be empty.
        if (!length || *length > left || (*length == 0 && !levels.empty())) {
            return std::nullopt;
        }
        levels.insert(levels.end(), *length, is_wet ? 0 : kNone);
        if (levels.empty() && is_wet) {
            return std::nullopt;
        }
    }
    return code ? std::optional{std::move(levels)} : std::nullopt;
}

}  // namespace

ByteBuffer WaterCodec::pack(const WaterSheet& water) {
    const auto levels = water.levels();
    std::vector<std::uint32_t> errors;
    Neighbour near{water.side()};
    for (std::size_t i = 0; i < levels.size(); ++i) {
        if (levels[i] != kNone) {
            errors.push_back(RiceCode::folded(levels[i] - near.guess(levels, i)));
            near.remember(levels[i]);
        }
    }
    BitWriter writer;
    const auto write = [&](std::span<const std::uint32_t> values) {
        const auto code = RiceCode::best_for(values);
        code.write_start(writer);
        for (const auto value : values) {
            code.write(writer, value);
        }
    };
    write(stretches_of(levels));
    write(errors);
    return writer.take();
}

std::optional<WaterSheet> WaterCodec::unpack(ByteView bytes, std::size_t side) {
    BitReader reader{bytes};
    auto levels = read_stretches(reader, side * side);
    const auto code = levels ? RiceCode::read_start(reader) : std::nullopt;
    if (!code) {
        return std::nullopt;
    }
    Neighbour near{side};
    for (std::size_t i = 0; i < levels->size(); ++i) {
        auto& level = (*levels)[i];
        if (level == kNone) {
            continue;
        }
        const auto error = code->read(reader, kLargestError);
        if (!error) {
            return std::nullopt;
        }
        level = near.guess(*levels, i) + RiceCode::unfolded(*error);
        if (level < -kHighest || level > kHighest) {
            return std::nullopt;
        }
        near.remember(level);
    }
    return reader.is_finished() ? std::optional{WaterSheet{side, std::move(*levels)}} : std::nullopt;
}

}  // namespace vw
