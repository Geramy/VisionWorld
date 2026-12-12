#include <VWClientCore/Net/ServerAddress.hpp>

#include <algorithm>
#include <charconv>

namespace vw::client {
namespace {

constexpr std::string_view kSpaces = " \t\r\n";

std::string_view trimmed(std::string_view text) {
    const auto first = text.find_first_not_of(kSpaces);
    return first == std::string_view::npos
               ? std::string_view{}
               : text.substr(first, text.find_last_not_of(kSpaces) - first + 1);
}

std::optional<std::uint16_t> parse_port(std::string_view text) {
    std::uint16_t port = 0;
    const auto* end = text.data() + text.size();
    const auto [stopped_at, error] = std::from_chars(text.data(), end, port);
    return error == std::errc{} && stopped_at == end && port != 0 ? std::optional{port}
                                                                  : std::nullopt;
}

}  // namespace

std::optional<ServerAddress> ServerAddress::parse(std::string_view text) {
    text = trimmed(text);
    auto host = text;
    std::string_view after_host;
    if (text.starts_with('[')) {
        const auto close = text.find(']');
        if (close == std::string_view::npos) {
            return std::nullopt;
        }
        host = text.substr(1, close - 1);
        after_host = text.substr(close + 1);
    } else if (std::ranges::count(text, ':') == 1) {
        const auto colon = text.find(':');
        host = text.substr(0, colon);
        after_host = text.substr(colon);
    }
    if (host.empty() || host.find_first_of(kSpaces) != std::string_view::npos) {
        return std::nullopt;
    }
    if (after_host.empty()) {
        return ServerAddress{std::string{host}};
    }
    const auto port = after_host.front() == ':' ? parse_port(after_host.substr(1)) : std::nullopt;
    return port ? std::optional{ServerAddress{std::string{host}, *port}} : std::nullopt;
}

std::vector<ServerAddress> ServerAddress::parse_list(std::string_view text) {
    std::vector<ServerAddress> addresses;
    for (bool is_last = false; !is_last;) {
        const auto comma = text.find(',');
        is_last = comma == std::string_view::npos;
        const auto address = parse(text.substr(0, comma));
        if (!address) {
            return {};
        }
        addresses.push_back(*address);
        text.remove_prefix(is_last ? text.size() : comma + 1);
    }
    return addresses;
}

}  // namespace vw::client
