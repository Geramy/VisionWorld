#include <VWServer/Scripting/ScriptAiTransport.hpp>

#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstring>
#include <sstream>

#ifdef VW_HAS_OPENSSL
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#endif

namespace vw::server {
namespace {

std::string decode_chunked(std::string_view raw, std::size_t max_bytes) {
    std::string out;
    std::size_t pos = 0;
    while (pos < raw.size() && out.size() < max_bytes) {
        const auto crlf = raw.find("\r\n", pos);
        if (crlf == std::string_view::npos) { break; }
        std::size_t chunk_len = 0;
        const auto hex = raw.substr(pos, crlf - pos);
        const auto semi = hex.find(';');
        const auto digits = semi == std::string_view::npos ? hex : hex.substr(0, semi);
        if (std::from_chars(digits.data(), digits.data() + digits.size(), chunk_len, 16).ec != std::errc{}) {
            break;
        }
        pos = crlf + 2;
        if (chunk_len == 0) { break; }
        const std::size_t take = std::min({chunk_len, raw.size() - pos, max_bytes - out.size()});
        out.append(raw.substr(pos, take));
        pos += chunk_len + 2;
    }
    return out;
}

ScriptAiHttpResult parse_http_response(const std::string& raw, std::size_t max_bytes) {
    ScriptAiHttpResult res;
    const auto header_end = raw.find("\r\n\r\n");
    if (header_end == std::string::npos) {
        res.error = "Malformed HTTP response from AI service.";
        return res;
    }
    const std::string_view headers{raw.data(), header_end};
    const auto first_line_end = headers.find("\r\n");
    const auto status_line = headers.substr(0, first_line_end);
    const auto sp1 = status_line.find(' ');
    if (sp1 == std::string_view::npos) {
        res.error = "Missing HTTP status line.";
        return res;
    }
    const auto code_sv = status_line.substr(sp1 + 1);
    int code = 0;
    std::from_chars(code_sv.data(), code_sv.data() + code_sv.size(), code);
    res.status_code = code;

    std::string lower_headers(headers);
    std::ranges::transform(lower_headers, lower_headers.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const std::string_view body_view{raw.data() + header_end + 4, raw.size() - (header_end + 4)};
    if (lower_headers.find("transfer-encoding: chunked") != std::string::npos) {
        res.body = decode_chunked(body_view, max_bytes);
    } else {
        res.body.assign(body_view.substr(0, max_bytes));
    }
    return res;
}

int connect_tcp(const ScriptAiTransport::ParsedUrl& url, int timeout_s, std::string& err) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* list = nullptr;
    if (getaddrinfo(url.host.c_str(), url.port.c_str(), &hints, &list) != 0 || list == nullptr) {
        err = "Could not resolve AI host.";
        return -1;
    }
    int fd = -1;
    for (addrinfo* p = list; p != nullptr; p = p->ai_next) {
        fd = ::socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd < 0) { continue; }
        timeval tv{};
        tv.tv_sec = std::max(1, timeout_s);
        ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        if (::connect(fd, p->ai_addr, p->ai_addrlen) == 0) { break; }
        ::close(fd);
        fd = -1;
    }
    freeaddrinfo(list);
    if (fd < 0) { err = "Could not connect to AI service."; }
    return fd;
}

}  // namespace

bool ScriptAiTransport::parse_url(std::string_view url, ParsedUrl& out) {
    out = {};
    if (url.starts_with("https://")) {
        out.is_https = true;
        url.remove_prefix(8);
    } else if (url.starts_with("http://")) {
        out.is_https = false;
        url.remove_prefix(7);
    } else {
        return false;
    }
    const auto slash = url.find('/');
    const auto authority = slash == std::string_view::npos ? url : url.substr(0, slash);
    out.path = slash == std::string_view::npos ? "/" : std::string{url.substr(slash)};
    if (authority.empty() || authority.find('@') != std::string_view::npos) { return false; }
    const auto colon = authority.rfind(':');
    if (colon != std::string_view::npos) {
        out.host = std::string{authority.substr(0, colon)};
        out.port = std::string{authority.substr(colon + 1)};
    } else {
        out.host = std::string{authority};
        out.port = out.is_https ? "443" : "80";
    }
    return !out.host.empty() && !out.port.empty();
}

ScriptAiHttpResult ScriptAiTransport::post_json(const ScriptAiConfig& config,
                                                std::string_view request_json) {
    ScriptAiHttpResult result;
    ParsedUrl url;
    if (!parse_url(config.endpoint, url)) {
        result.error = "Invalid AI endpoint URL.";
        return result;
    }
    if (url.is_https) {
#ifndef VW_HAS_OPENSSL
        result.error = "HTTPS AI transport is unavailable in this build (OpenSSL not linked).";
        return result;
#endif
    }
    const std::string token = config.resolve_token();
    if (url.is_https && token.empty()) {
        result.error = "AI service token is not configured on the server.";
        return result;
    }

    const int fd = connect_tcp(url, config.total_timeout_seconds, result.error);
    if (fd < 0) { return result; }

    std::ostringstream req;
    req << "POST " << url.path << " HTTP/1.1\r\n"
        << "Host: " << url.host << "\r\n"
        << "Content-Type: application/json\r\n"
        << "Accept: application/json\r\n"
        << "Connection: close\r\n";
    if (!token.empty()) { req << "Authorization: Bearer " << token << "\r\n"; }
    req << "Content-Length: " << request_json.size() << "\r\n\r\n" << request_json;
    const std::string wire = req.str();
    const std::size_t raw_limit = config.max_response_bytes + 8192;
    std::string raw;

    if (url.is_https) {
#ifdef VW_HAS_OPENSSL
        SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
        if (ctx == nullptr) { ::close(fd); result.error = "TLS context init failed."; return result; }
        SSL_CTX_set_default_verify_paths(ctx);
        SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);
        SSL* ssl = SSL_new(ctx);
        SSL_set_fd(ssl, fd);
        SSL_set_tlsext_host_name(ssl, url.host.c_str());
        X509_VERIFY_PARAM_set1_host(SSL_get0_param(ssl), url.host.c_str(), url.host.size());
        if (SSL_connect(ssl) != 1) {
            SSL_free(ssl); SSL_CTX_free(ctx); ::close(fd);
            result.error = "TLS handshake with AI service failed.";
            return result;
        }
        std::size_t sent = 0;
        while (sent < wire.size()) {
            const int n = SSL_write(ssl, wire.data() + sent, static_cast<int>(wire.size() - sent));
            if (n <= 0) { break; }
            sent += static_cast<std::size_t>(n);
        }
        char buf[4096];
        while (raw.size() < raw_limit) {
            const int n = SSL_read(ssl, buf, static_cast<int>(std::min(sizeof(buf), raw_limit - raw.size())));
            if (n <= 0) { break; }
            raw.append(buf, static_cast<std::size_t>(n));
        }
        SSL_shutdown(ssl);
        SSL_free(ssl);
        SSL_CTX_free(ctx);
#endif
    } else {
        std::size_t sent = 0;
        while (sent < wire.size()) {
            const ssize_t n = ::send(fd, wire.data() + sent, wire.size() - sent, 0);
            if (n <= 0) { break; }
            sent += static_cast<std::size_t>(n);
        }
        char buf[4096];
        while (raw.size() < raw_limit) {
            const ssize_t n = ::recv(fd, buf, std::min(sizeof(buf), raw_limit - raw.size()), 0);
            if (n <= 0) { break; }
            raw.append(buf, static_cast<std::size_t>(n));
        }
    }
    ::close(fd);
    return parse_http_response(raw, config.max_response_bytes);
}

}  // namespace vw::server
