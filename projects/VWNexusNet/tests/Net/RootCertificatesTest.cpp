#include "FileOfTest.hpp"
#include "StandInNetwork.hpp"

#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>

#include <gtest/gtest.h>

#include <support/localhost_cert.hpp>

#include <fstream>
#include <string>

namespace vw::nexus {
namespace {

class RootCertificatesTest : public ::testing::Test {
protected:
    RootCertificatesTest() : settings_(network_.settings()) {}
    ~RootCertificatesTest() override { std::filesystem::remove_all(directory_); }

    /// Why a device does not get in. Empty when it does.
    std::string refusal(const std::filesystem::path& certificates) {
        settings_.ca_file = certificates;
        try {
            NexusSession{settings_, {FileIdentity::load_or_create(directory_ / "identity.json"),
                                     "device", directory_ / "network.json"}}
                .join();
        } catch (const std::exception& error) {
            return error.what();
        }
        return {};
    }

    std::filesystem::path directory_ = test::FileOfTest::named("data");
    test::StandInNetwork network_{(std::filesystem::create_directories(directory_), directory_)};
    NetworkSettings settings_;
};

TEST_F(RootCertificatesTest, LetInWhoTrustsTheServer) {
    EXPECT_EQ(refusal(settings_.ca_file), "");
}

TEST_F(RootCertificatesTest, SayThatTheyAreMissing) {
    EXPECT_EQ(refusal(directory_ / "root-certificates.pem"),
              "no root certificates in root-certificates.pem");
    std::ofstream{directory_ / "empty.pem"} << "nothing\n";
    EXPECT_EQ(refusal(directory_ / "empty.pem"), "no root certificates in empty.pem");
}

TEST_F(RootCertificatesTest, RefuseAServerThatTheyDoNotVouchFor) {
    const auto other = directory_ / "other.pem";
    ASSERT_TRUE(test_support::make_localhost_cert(other, directory_ / "other-key.pem"));
    EXPECT_NE(refusal(other).find("SSL server verification failed"), std::string::npos);
}

TEST_F(RootCertificatesTest, RefuseAServerOfAnotherName) {
    settings_.server = "127.0.0.1";
    EXPECT_NE(refusal(settings_.ca_file).find("verification failed"), std::string::npos);
}

}  // namespace
}  // namespace vw::nexus
