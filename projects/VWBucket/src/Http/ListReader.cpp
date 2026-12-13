#include <VWBucket/Http/ListReader.hpp>

#include <VWFiles/Bucket/BucketTrouble.hpp>

#include <array>
#include <charconv>
#include <string>

namespace vw::bucket {
namespace {

/// What is between <name> and </name>, and takes it and all before it off `text`.
std::optional<std::string_view> take(std::string_view& text, std::string_view name) {
    const auto begins = "<" + std::string{name} + ">";
    const auto ends = "</" + std::string{name} + ">";
    const auto from = text.find(begins);
    if (from == std::string_view::npos) {
        return std::nullopt;
    }
    const auto rest = text.substr(from + begins.size());
    const auto to = rest.find(ends);
    if (to == std::string_view::npos) {
        return std::nullopt;
    }
    text = rest.substr(to + ends.size());
    return rest.substr(0, to);
}

std::optional<std::string_view> look(std::string_view text, std::string_view name) {
    return take(text, name);
}

template <typename Number>
std::optional<Number> number(std::string_view text) {
    Number value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc{} && end == text.data() + text.size() ? std::optional{value} : std::nullopt;
}

}  // namespace

std::optional<std::chrono::sys_seconds> ListReader::time(std::string_view text) {
    using namespace std::chrono;
    constexpr std::string_view kShape = "0000-00-00T00:00:00";
    constexpr std::array<std::pair<std::size_t, std::size_t>, 6> kPlaces{
        {{0, 4}, {5, 2}, {8, 2}, {11, 2}, {14, 2}, {17, 2}}};
    if (text.size() <= kShape.size() || text.back() != 'Z') {
        return std::nullopt;
    }
    std::array<int, kPlaces.size()> parts{};
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const auto part = number<int>(text.substr(kPlaces[i].first, kPlaces[i].second));
        if (!part) {
            return std::nullopt;
        }
        parts[i] = *part;
    }
    const year_month_day date{year{parts[0]}, month{static_cast<unsigned>(parts[1])},
                              day{static_cast<unsigned>(parts[2])}};
    return date.ok() ? std::optional{sys_days{date} + hours{parts[3]} + minutes{parts[4]} + seconds{parts[5]}}
                     : std::nullopt;
}

std::vector<files::BucketEntry> ListReader::read(std::string_view answer) {
    if (answer.find("<ListBucketResult") == std::string_view::npos) {
        throw files::BucketTrouble("it answers with something that is no list");
    }
    std::vector<files::BucketEntry> entries;
    while (const auto one = take(answer, "Contents")) {
        const auto name = look(*one, "Key");
        const auto size = number<std::uint64_t>(look(*one, "Size").value_or(""));
        const auto changed_at = time(look(*one, "LastModified").value_or(""));
        if (!name || !size || !changed_at) {
            throw files::BucketTrouble("its list cannot be read");
        }
        entries.push_back({std::string{*name}, *size, *changed_at});
    }
    return entries;
}

}  // namespace vw::bucket
