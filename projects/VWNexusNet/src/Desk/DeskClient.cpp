#include <VWNexusNet/Desk/DeskClient.hpp>

#include <VWNexusNet/Desk/DeskRequest.hpp>
#include <VWNexusNet/Desk/TlsIdentity.hpp>

#include <VWSchemas/nexus/WorldCode_generated.h>
#include <VWClientCore/Net/WorldBusy.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <httplib.h>

#include <span>
#include <stdexcept>

namespace vw::nexus {

std::string DeskClient::ask_for_invite(const DeskSettings& desk, std::chrono::seconds timeout) {
    httplib::SSLClient connection{desk.host, desk.port};
    connection.set_connection_timeout(timeout);
    connection.set_max_timeout(timeout);
    connection.set_follow_location(false);
    connection.set_payload_max_length(DeskRequest::kMaxAnswerBytes);
    connection.set_session_verifier([&](httplib::tls::session_t session) {
        return TlsIdentity::is_shown(static_cast<ssl_st*>(session), desk.owner)
                   ? httplib::SSLVerifierResponse::CertificateAccepted
                   : httplib::SSLVerifierResponse::CertificateRejected;
    });
    if (!TlsIdentity::require_tls13(static_cast<ssl_ctx_st*>(connection.tls_context()))) {
        throw std::runtime_error("cannot set up TLS");
    }

    const auto answer = connection.Post(DeskRequest::kPath);
    if (!answer) {
        throw std::runtime_error("the desk of the world does not answer: " +
                                 httplib::to_string(answer.error()));
    }
    if (answer->status == httplib::StatusCode::TooManyRequests_429) {
        throw client::WorldBusy("the desk of the world asks to come back soon");
    }
    if (answer->status != httplib::StatusCode::OK_200) {
        throw std::runtime_error("the desk of the world gives no code now (" +
                                 std::to_string(answer->status) + ")");
    }
    const auto code = packets::TablePayload<wire::WorldCode>::parse(
        std::as_bytes(std::span{answer->body.data(), answer->body.size()}));
    if (!code) {
        throw std::runtime_error("the desk of the world gave something that is no code");
    }
    return code->table().invite()->str();
}

}  // namespace vw::nexus
