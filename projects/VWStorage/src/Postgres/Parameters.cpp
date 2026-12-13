#include <VWStorage/Postgres/Parameters.hpp>

#include <array>
#include <cstdio>
#include <string_view>

namespace vw::storage {

void Parameters::add(float value) {
    // Nine digits give back exactly the same number.
    std::array<char, 32> text{};
    static_cast<void>(
        std::snprintf(text.data(), text.size(), "%.9g", static_cast<double>(value)));
    add_text(text.data());
}

void Parameters::add(ByteView value) {
    values_.push_back({.is_null = false,
                       .is_binary = true,
                       .bytes = {reinterpret_cast<const char*>(value.data()), value.size()}});
}

void Parameters::add(const std::vector<std::string>& values) {
    std::string text = "{";
    for (const auto& value : values) {
        text += text.size() == 1 ? "\"" : ",\"";
        for (const auto letter : value) {
            if (letter == '"' || letter == '\\') {
                text += '\\';
            }
            text += letter;
        }
        text += '"';
    }
    add_text(text + "}");
}

void Parameters::add(const std::vector<std::optional<std::array<std::uint8_t, 32>>>& keys) {
    constexpr std::string_view kDigits = "0123456789abcdef";
    std::string text = "{";
    for (const auto& key : keys) {
        text += text.size() == 1 ? "" : ",";
        if (!key) {
            text += "NULL";
            continue;
        }
        text += "\"\\\\x";
        for (const auto byte : *key) {
            text += kDigits[byte >> 4U];
            text += kDigits[byte & 0xFU];
        }
        text += '"';
    }
    add_text(text + "}");
}

}  // namespace vw::storage
