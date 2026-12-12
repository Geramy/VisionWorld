#include <VWNexusNet/Desk/DeskVisit.hpp>

#include <VWNexusNet/Desk/DeskRequest.hpp>

#include <openssl/err.h>
#include <openssl/ssl.h>
#include <poll.h>

#include <array>
#include <utility>

namespace vw::nexus {
namespace {

constexpr int kNotFound = 404;
constexpr int kTooLarge = 413;
constexpr std::size_t kMaxRequestBytes = 1024;

}  // namespace

void DeskVisit::Free::operator()(ssl_st* tls) const {
    SSL_free(tls);
}

DeskVisit::DeskVisit(net::Socket socket, ssl_ctx_st* tls, std::string from, TimePoint ends_at)
    : socket_(std::move(socket)),
      tls_(SSL_new(tls)),
      from_(std::move(from)),
      ends_at_(ends_at),
      events_(POLLIN) {
    if (!tls_ || SSL_set_fd(tls_.get(), socket_.descriptor()) != 1) {
        end();
    }
}

template <typename Call>
int DeskVisit::attempt(Call&& call) {
    // All visits share this thread and so OpenSSL's list of errors, which has to be
    // empty for SSL_get_error().
    ERR_clear_error();
    const auto result = call(tls_.get());
    if (result > 0) {
        return result;
    }
    switch (SSL_get_error(tls_.get(), result)) {
        case SSL_ERROR_WANT_READ:
            events_ = POLLIN;
            break;
        case SSL_ERROR_WANT_WRITE:
            events_ = POLLOUT;
            break;
        default:
            end();
    }
    return 0;
}

void DeskVisit::proceed() {
    if (state_ == State::Handshake && attempt(SSL_accept) > 0) {
        state_ = State::Request;
    }
    if (state_ == State::Request) {
        read_request();
    }
    if (state_ == State::Answer && attempt([this](ssl_st* tls) {
            return SSL_write(tls, answer_.data(), static_cast<int>(answer_.size()));
        }) > 0) {
        SSL_shutdown(tls_.get());
        end();
    }
}

void DeskVisit::answer(const CodeDesk::Answer& answer) {
    answer_ = "HTTP/1.1 " + std::to_string(answer.status) +
              " \r\nConnection: close\r\nContent-Type: application/octet-stream\r\nContent-Length: " +
              std::to_string(answer.body.size()) + "\r\n\r\n";
    answer_.append(reinterpret_cast<const char*>(answer.body.data()), answer.body.size());
    state_ = State::Answer;
    proceed();
}

// The desk knows one request, which has no body.
void DeskVisit::read_request() {
    static const auto kExpected = std::string{"POST "} + DeskRequest::kPath + " HTTP/1.1\r\n";
    std::array<char, kMaxRequestBytes> part;
    while (request_.find("\r\n\r\n") == std::string::npos) {
        if (request_.size() >= kMaxRequestBytes) {
            answer({kTooLarge, {}});
            return;
        }
        const auto size = attempt([&](ssl_st* tls) {
            return SSL_read(tls, part.data(), static_cast<int>(kMaxRequestBytes - request_.size()));
        });
        if (size == 0) {
            return;
        }
        request_.append(part.data(), static_cast<std::size_t>(size));
    }
    if (!request_.starts_with(kExpected)) {
        answer({kNotFound, {}});
    } else if (request_.find("\r\nContent-Length: 0\r\n") == std::string::npos) {
        answer({kTooLarge, {}});
    } else {
        state_ = State::Waiting;
    }
}

}  // namespace vw::nexus
