#include "GlbLists.hpp"

#include "GlbNumbers.hpp"

#include <algorithm>
#include <cstring>
#include <limits>
#include <string>

namespace vw::scan {
namespace {

/// glTF allows no more.
constexpr std::size_t kLargestStride = 252;

constexpr std::size_t kSignedByte = 5120;
constexpr std::size_t kByte = 5121;
constexpr std::size_t kSignedShort = 5122;
constexpr std::size_t kShort = 5123;
constexpr std::size_t kInt = 5125;
constexpr std::size_t kFloat = 5126;

template <typename Value>
Value value_at(ByteView bytes, std::size_t at) {
    Value value{};
    std::memcpy(&value, bytes.data() + at, sizeof value);
    return value;
}

template <typename Value>
float whole_at(ByteView bytes, std::size_t at, bool is_share) {
    const auto value = static_cast<float>(value_at<Value>(bytes, at));
    return is_share ? std::max(value / static_cast<float>(std::numeric_limits<Value>::max()), -1.0F) : value;
}

std::size_t size_of(std::size_t kind) {
    switch (kind) {
        case kSignedByte:
        case kByte: return 1;
        case kSignedShort:
        case kShort: return 2;
        case kInt:
        case kFloat: return 4;
        default: throw ModelStop{ModelTrouble::kNotSupported};
    }
}

template <std::size_t Parts>
constexpr std::string_view kTypeOf = Parts == 2 ? "VEC2" : Parts == 3 ? "VEC3" : "VEC4";

}  // namespace

GlbLists::Values GlbLists::values(std::size_t accessor, std::string_view type, std::size_t parts) const {
    const flexbuffers::Map found = data_.entry("accessors", accessor);
    if (!found["sparse"].IsNull() || found["bufferView"].IsNull()) {
        throw ModelStop{ModelTrouble::kNotSupported};
    }
    if (found["type"].AsString().str() != type) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    Values values;
    values.count = GlbNumbers::needed(found["count"]);
    if (values.count > data_.limits().triangles * 3) {
        throw ModelStop{ModelTrouble::kTooManyTriangles};
    }
    values.kind = GlbNumbers::needed(found["componentType"]);
    values.is_share = found["normalized"].AsBool();
    const std::size_t size = size_of(values.kind) * parts;
    const std::size_t view = GlbNumbers::needed(found["bufferView"]);
    values.stride = GlbNumbers::whole(data_.entry("bufferViews", view)["byteStride"]).value_or(size);
    values.bytes = data_.view(view);
    GlbData::take(values.bytes, GlbNumbers::whole(found["byteOffset"]).value_or(0));
    if (values.stride < size || values.stride > kLargestStride || values.count == 0 ||
        (values.count - 1) * values.stride + size > values.bytes.size()) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    return values;
}

float GlbLists::float_at(const Values& values, std::size_t at) {
    switch (values.kind) {
        case kFloat: return value_at<float>(values.bytes, at);
        case kShort: return whole_at<std::uint16_t>(values.bytes, at, values.is_share);
        case kByte: return whole_at<std::uint8_t>(values.bytes, at, values.is_share);
        case kSignedShort: return whole_at<std::int16_t>(values.bytes, at, values.is_share);
        case kSignedByte: return whole_at<std::int8_t>(values.bytes, at, values.is_share);
        default: throw ModelStop{ModelTrouble::kNotSupported};
    }
}

template <std::size_t Parts>
std::vector<std::array<float, Parts>> GlbLists::floats(std::size_t accessor) const {
    const Values from = values(accessor, kTypeOf<Parts>, Parts);
    std::vector<std::array<float, Parts>> all(from.count);
    for (std::size_t i = 0; i < all.size(); ++i) {
        for (std::size_t part = 0; part < Parts; ++part) {
            all[i][part] = float_at(from, i * from.stride + part * size_of(from.kind));
        }
    }
    return all;
}

template std::vector<std::array<float, 2>> GlbLists::floats<2>(std::size_t) const;
template std::vector<std::array<float, 3>> GlbLists::floats<3>(std::size_t) const;
template std::vector<std::array<float, 4>> GlbLists::floats<4>(std::size_t) const;

std::vector<float> GlbLists::scalars(std::size_t accessor) const {
    const Values from = values(accessor, "SCALAR", 1);
    std::vector<float> all(from.count);
    for (std::size_t i = 0; i < all.size(); ++i) {
        all[i] = float_at(from, i * from.stride);
    }
    return all;
}

std::vector<std::array<float, 3>> GlbLists::colors(std::size_t accessor) const {
    if (data_.entry("accessors", accessor)["type"].AsString().str() == kTypeOf<3>) {
        return floats<3>(accessor);
    }
    const auto all = floats<4>(accessor);
    std::vector<std::array<float, 3>> colors(all.size());
    std::ranges::transform(all, colors.begin(), [](const auto& c) { return std::array{c[0], c[1], c[2]}; });
    return colors;
}

std::vector<std::uint32_t> GlbLists::corners(std::size_t accessor) const {
    const Values from = values(accessor, "SCALAR", 1);
    std::vector<std::uint32_t> all(from.count);
    for (std::size_t i = 0; i < all.size(); ++i) {
        const std::size_t at = i * from.stride;
        switch (from.kind) {
            case kByte: all[i] = value_at<std::uint8_t>(from.bytes, at); break;
            case kShort: all[i] = value_at<std::uint16_t>(from.bytes, at); break;
            case kInt: all[i] = value_at<std::uint32_t>(from.bytes, at); break;
            default: throw ModelStop{ModelTrouble::kDamaged};
        }
    }
    return all;
}

}  // namespace vw::scan
