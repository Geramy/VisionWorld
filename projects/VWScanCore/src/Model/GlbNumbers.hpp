#pragma once

#include <VWScanCore/Model/IModelReader.hpp>

#include <flatbuffers/flexbuffers.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

namespace vw::scan {

/// Reads numbers out of the description in a .glb file, and stops at those that make no sense.
struct GlbNumbers {
    /// Nothing when it is missing; stops when it is no whole number from 0 upwards.
    [[nodiscard]] static std::optional<std::size_t> whole(flexbuffers::Reference value) {
        if (value.IsNull()) {
            return std::nullopt;
        }
        if (value.IsUInt()) {
            return static_cast<std::size_t>(value.AsUInt64());
        }
        if (!value.IsInt() || value.AsInt64() < 0) {
            throw ModelStop{ModelTrouble::kDamaged};
        }
        return static_cast<std::size_t>(value.AsInt64());
    }

    [[nodiscard]] static std::size_t needed(flexbuffers::Reference value) {
        const auto number = whole(value);
        return number ? *number : throw ModelStop{ModelTrouble::kDamaged};
    }

    [[nodiscard]] static float real(flexbuffers::Reference value, float otherwise) {
        if (value.IsNull()) {
            return otherwise;
        }
        // Larger numbers do not fit into a float, and no thing needs them.
        if (!value.IsNumeric() || !(std::abs(value.AsDouble()) < 1e9)) {
            throw ModelStop{ModelTrouble::kDamaged};
        }
        return static_cast<float>(value.AsDouble());
    }

    template <std::size_t Count>
    [[nodiscard]] static std::array<float, Count> list(flexbuffers::Reference value,
                                                       std::array<float, Count> otherwise) {
        if (value.IsNull()) {
            return otherwise;
        }
        if (!value.IsUntypedVector() || value.AsVector().size() != Count) {
            throw ModelStop{ModelTrouble::kDamaged};
        }
        std::array<float, Count> all{};
        for (std::size_t i = 0; i < Count; ++i) {
            all[i] = real(value.AsVector()[i], 0.0F);
        }
        return all;
    }
};

}  // namespace vw::scan
