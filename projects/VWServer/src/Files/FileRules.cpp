#include <VWServer/Files/FileRules.hpp>

#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string>

namespace vw::server {
namespace {

std::optional<std::uint32_t> number_in(const char* name) {
    const auto* text = std::getenv(name);
    constexpr std::size_t kMostDigits = 9;
    const std::string digits = text == nullptr ? "" : text;
    if (text == nullptr) {
        return std::nullopt;
    }
    if (digits.empty() || digits.size() > kMostDigits ||
        digits.find_first_not_of("0123456789") != std::string::npos) {
        throw std::invalid_argument{std::string{name} + " has to be a whole number"};
    }
    return static_cast<std::uint32_t>(std::stoul(digits));
}

}  // namespace

FileRules FileRules::from_environment() {
    constexpr std::uint32_t kMegabyte = 20;
    constexpr std::uint32_t kHoursPerDay = 24;
    FileRules rules;
    auto& models = rules.models;
    if (const auto megabytes = number_in("VW_FILES_PERSON_MB")) {
        models.person_bytes = std::uint64_t{*megabytes} << kMegabyte;
    }
    models.per_day = number_in("VW_FILES_PERSON_PER_DAY").value_or(models.per_day);
    if (const auto days = number_in("VW_FILES_UNUSED_DAYS")) {
        models.unused_for = std::chrono::hours{std::uint64_t{*days} * kHoursPerDay};
    }
    return rules;
}

}  // namespace vw::server
