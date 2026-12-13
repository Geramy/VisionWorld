#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <array>
#include <concepts>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace vw::storage {

/// The values for $1, $2 and so on of one statement. They travel beside the SQL and
/// never become part of it.
class Parameters {
public:
    Parameters() = default;

    template <typename... Values>
    explicit Parameters(const Values&... values) {
        (add(values), ...);
    }

    void add(bool value) { add_text(value ? "t" : "f"); }
    void add(float value);
    void add(const std::string& value) { add_text(value); }
    void add(ByteView value);
    void add(const ByteBuffer& value) { add(ByteView{value}); }
    void add(const std::array<std::uint8_t, 32>& key) { add(std::as_bytes(std::span{key})); }

    /// Ids go through as the signed number with the same bits.
    template <typename Number>
        requires((std::integral<Number> || std::is_enum_v<Number>) && !std::same_as<Number, bool>)
    void add(Number value) {
        add_text(std::to_string(static_cast<std::int64_t>(value)));
    }

    template <typename Value>
    void add(const std::optional<Value>& value) {
        if (value) {
            add(*value);
        } else {
            values_.push_back({.is_null = true, .bytes = {}});
        }
    }

    /// For `$1::bigint[]`.
    template <typename Number>
    void add(const std::vector<Number>& values) {
        std::string text = "{";
        for (const auto& value : values) {
            text += text.size() == 1 ? "" : ",";
            text += item(value);
        }
        add_text(text + "}");
    }

    /// For `$1::text[]`.
    void add(const std::vector<std::string>& values);
    /// For `$1::bytea[]`.
    void add(const std::vector<std::optional<std::array<std::uint8_t, 32>>>& keys);

    struct Value {
        bool is_null = false;
        bool is_binary = false;
        std::string bytes;
    };

    [[nodiscard]] const std::vector<Value>& values() const { return values_; }

private:
    template <typename Number>
    [[nodiscard]] static std::string item(const Number& value) {
        return std::to_string(static_cast<std::int64_t>(value));
    }
    template <typename Number>
    [[nodiscard]] static std::string item(const std::optional<Number>& value) {
        return value ? item(*value) : "NULL";
    }

    void add_text(std::string text) {
        values_.push_back({.is_null = false, .is_binary = false, .bytes = std::move(text)});
    }

    std::vector<Value> values_;
};

}  // namespace vw::storage
