#include <VWShared/Core/CommandLine.hpp>

#include <algorithm>
#include <cstddef>

namespace vw {

CommandLine::CommandLine(std::span<const char* const> arguments,
                         std::initializer_list<std::string_view> known_names) {
    for (std::size_t i = 0; i < arguments.size(); i += 2) {
        const std::string_view option = arguments[i];
        const auto name = option.substr(std::min<std::size_t>(2, option.size()));
        if (!option.starts_with("--") || std::ranges::find(known_names, name) == known_names.end()) {
            throw std::invalid_argument("unknown option '" + std::string{option} + "'");
        }
        if (i + 1 == arguments.size()) {
            throw std::invalid_argument("--" + std::string{name} + " needs a value");
        }
        values_.insert_or_assign(std::string{name}, arguments[i + 1]);
    }
}

std::string CommandLine::text(std::string_view name, std::string_view fallback) const {
    const auto found = values_.find(name);
    return found == values_.end() ? std::string{fallback} : found->second;
}

}  // namespace vw
