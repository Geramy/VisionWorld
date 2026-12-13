#pragma once

#include <charconv>
#include <concepts>
#include <initializer_list>
#include <map>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace vw {

/// Reads `--name value` pairs. Throws std::invalid_argument with a message for
/// the person who typed them.
class CommandLine {
public:
    CommandLine(std::span<const char* const> arguments,
                std::initializer_list<std::string_view> known_names)
        : CommandLine(arguments, std::span{known_names.begin(), known_names.size()}) {}
    CommandLine(std::span<const char* const> arguments,
                std::span<const std::string_view> known_names);

    [[nodiscard]] std::string text(std::string_view name, std::string_view fallback) const;

    template <std::unsigned_integral Number>
    [[nodiscard]] Number number(std::string_view name, Number fallback) const {
        const auto found = values_.find(name);
        if (found == values_.end()) {
            return fallback;
        }
        const auto& value = found->second;
        const auto* end = value.data() + value.size();
        Number result{};
        const auto [stopped_at, error] = std::from_chars(value.data(), end, result);
        if (error != std::errc{} || stopped_at != end) {
            throw std::invalid_argument("--" + std::string{name} + " cannot be '" + value + "'");
        }
        return result;
    }

private:
    std::map<std::string, std::string, std::less<>> values_;
};

}  // namespace vw
