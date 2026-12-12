#include <VWNexusNet/Desk/DeskServer.hpp>

#include <VWNexusNet/Desk/DeskClient.hpp>
#include <VWNexusNet/Desk/DeskRequest.hpp>

#include <VWClientCore/Net/WorldBusy.hpp>

#include <gtest/gtest.h>
#include <httplib.h>
#include <openssl/ssl.h>

#include <memory>

namespace vw::nexus {
namespace {

class DeskServerTest : public ::testing::Test {
protected:
    static constexpr std::chrono::seconds kTimeout{5};

    static lnsdk::Identity somebody() {
        lnsdk::Identity identity;
        identity.generate();
        return identity;
    }

    [[nodiscard]] DeskSettings desk_of(const lnsdk::Identity& owner) const {
        return {"127.0.0.1", server_.port(), PublicKey{owner.public_key()}};
    }

    [[nodiscard]] std::unique_ptr<httplib::SSLClient> stranger() const {
        auto client = std::make_unique<httplib::SSLClient>("127.0.0.1", server_.port());
        client->enable_server_certificate_verification(false);
        client->set_read_timeout(kTimeout);
        return client;
    }

    lnsdk::Identity owner_ = somebody();
    int codes_ = 0;
    CodeDesk desk_{[this] { return std::optional{"1000000" + std::to_string(++codes_)}; }, {}};
    DeskServer server_{desk_, owner_, "127.0.0.1", 0, {}};
};

TEST_F(DeskServerTest, GivesACodeToWhoeverKnowsItsKey) {
    EXPECT_EQ(DeskClient::ask_for_invite(desk_of(owner_), kTimeout), "10000001");
    EXPECT_EQ(DeskClient::ask_for_invite(desk_of(owner_), kTimeout), "10000002");
}

TEST_F(DeskServerTest, AnAppTakesNoCodeFromAnotherServer) {
    EXPECT_THROW(static_cast<void>(DeskClient::ask_for_invite(desk_of(somebody()), kTimeout)),
                 std::runtime_error);
    EXPECT_EQ(codes_, 0);
}

TEST_F(DeskServerTest, RefusesWhoeverAsksTooOften) {
    for (auto asked = 0; asked < 3; ++asked) {
        static_cast<void>(DeskClient::ask_for_invite(desk_of(owner_), kTimeout));
    }
    EXPECT_THROW(static_cast<void>(DeskClient::ask_for_invite(desk_of(owner_), kTimeout)),
                 client::WorldBusy);
    EXPECT_EQ(codes_, 3);
}

TEST_F(DeskServerTest, AnswersNothingElse) {
    auto client = stranger();
    for (const auto* path : {"/", "/v1", "/v1/code/", "/v1/code/../secret"}) {
        const auto answer = client->Get(path);
        ASSERT_TRUE(answer);
        EXPECT_EQ(answer->status, 404) << path;
    }
    EXPECT_EQ(codes_, 0);
}

TEST_F(DeskServerTest, TakesNoLargeRequest) {
    auto client = stranger();
    const auto answer =
        client->Post(DeskRequest::kPath, std::string(1'000'000, 'x'), "application/octet-stream");
    EXPECT_TRUE(!answer || answer->status == 413);
    EXPECT_EQ(codes_, 0);
}

TEST_F(DeskServerTest, TakesNoLongHeaders) {
    const httplib::Headers headers{{"Long", std::string(2'000, 'x')}};
    const auto answer = stranger()->Post(DeskRequest::kPath, headers);
    EXPECT_TRUE(!answer || answer->status == 413);
    EXPECT_EQ(codes_, 0);
}

TEST_F(DeskServerTest, SpeaksNoOldTls) {
    auto client = stranger();
    SSL_CTX_set_max_proto_version(static_cast<SSL_CTX*>(client->tls_context()), TLS1_2_VERSION);
    EXPECT_FALSE(client->Post(DeskRequest::kPath));
    EXPECT_EQ(codes_, 0);
}

}  // namespace
}  // namespace vw::nexus
