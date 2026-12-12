#include <VWNexusNet/Desk/DeskServer.hpp>

#include <VWNexusNet/Desk/DeskRequest.hpp>
#include <VWNexusNet/Desk/TlsIdentity.hpp>

#include <httplib.h>

#include <chrono>
#include <stdexcept>

namespace vw::nexus {
namespace {

constexpr std::size_t kThreads = 16;
constexpr std::size_t kMaxWaiting = 64;
constexpr std::size_t kMaxRequestBytes = 1024;
/// For each read and write, so that nobody holds a thread for long.
constexpr std::chrono::seconds kPatience{3};

}  // namespace

DeskServer::DeskServer(CodeDesk& desk, const lnsdk::Identity& owner, const std::string& address,
                       std::uint16_t port)
    : server_(std::make_unique<httplib::SSLServer>([&](httplib::tls::ctx_t context) {
          auto* const tls = static_cast<ssl_ctx_st*>(context);
          return TlsIdentity::require_tls13(tls) && TlsIdentity::show(tls, owner);
      })) {
    server_->new_task_queue = [] { return new httplib::ThreadPool(kThreads, kThreads, kMaxWaiting); };
    server_->set_keep_alive_max_count(1);
    server_->set_read_timeout(kPatience);
    server_->set_write_timeout(kPatience);
    server_->set_payload_max_length(kMaxRequestBytes);
    server_->Post(DeskRequest::kPath,
                  [&desk](const httplib::Request& request, httplib::Response& response) {
                      const auto answer = desk.ask(request.remote_addr);
                      response.status = answer.status;
                      response.set_content(reinterpret_cast<const char*>(answer.body.data()),
                                           answer.body.size(), "application/octet-stream");
                  });

    const auto bound = !server_->is_valid() ? -1
                       : port == 0          ? server_->bind_to_any_port(address)
                       : server_->bind_to_port(address, port) ? port
                                                              : -1;
    if (bound <= 0) {
        throw std::runtime_error("the desk cannot listen on " + address + ":" +
                                 std::to_string(port));
    }
    port_ = static_cast<std::uint16_t>(bound);
    thread_ = std::jthread{[this] { server_->listen_after_bind(); }};
    server_->wait_until_ready();
}

DeskServer::~DeskServer() {
    server_->stop();
}

}  // namespace vw::nexus
