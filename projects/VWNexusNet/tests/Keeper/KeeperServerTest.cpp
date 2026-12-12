#include <VWNexusNet/Keeper/KeeperServer.hpp>

#include <VWNexusNet/Keeper/KeeperClient.hpp>
#include <VWNexusNet/Keeper/LocalSocket.hpp>
#include <VWNexusNet/Keeper/LocalTalk.hpp>

#include <gtest/gtest.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <list>

namespace vw::nexus {
namespace {

using Clock = std::chrono::steady_clock;
using Wish = KeeperRequest::Wish;

class KeeperServerTest : public ::testing::Test {
protected:
    static constexpr std::chrono::seconds kTimeout{5};

    /// The name of a socket must be short.
    static std::filesystem::path path() {
        return "/tmp/vw-keeper-test-" + std::to_string(::getpid()) + ".sock";
    }

    KeeperServerTest() = default;
    ~KeeperServerTest() override { std::filesystem::remove(path()); }

    [[nodiscard]] KeeperServer serve(const KeeperRights& rights) {
        return {path(), rights, [this](const KeeperRequest& request) {
                    ++answers_;
                    return std::string{request.key.begin(), request.key.end()};
                }};
    }

    static std::optional<std::string> ask(Wish wish, std::uint8_t key = 'k') {
        KeeperRequest request{wish};
        request.key.fill(key);
        return KeeperClient{path(), kTimeout}.ask(request);
    }

    /// What comes back for bytes that no program of ours sends.
    static std::optional<std::string> send(std::string_view bytes) {
        const auto connection = LocalSocket::connect(path());
        static_cast<void>(LocalTalk::say(connection, bytes, Clock::now() + kTimeout));
        return LocalTalk::hear(connection, 1, Clock::now() + kTimeout);
    }

    const uid_t me_ = ::getuid();
    const uid_t other_ = me_ + 1;
    std::atomic<int> answers_ = 0;
};

TEST_F(KeeperServerTest, TheDeskAndTheWorldGetOnlyWhatIsTheirs) {
    {
        const auto keeper = serve({.desk = me_, .world = other_});
        EXPECT_EQ(ask(Wish::PlayerCode), std::string(32, 'k'));
        EXPECT_EQ(ask(Wish::DeskCertificate), std::string(32, 'k'));
        EXPECT_FALSE(ask(Wish::WorldPlace));
        EXPECT_FALSE(ask(Wish::WorldCertificate));
    }
    const auto keeper = serve({.desk = other_, .world = me_});
    EXPECT_TRUE(ask(Wish::WorldPlace));
    EXPECT_TRUE(ask(Wish::WorldCertificate));
    EXPECT_FALSE(ask(Wish::PlayerCode));
    EXPECT_FALSE(ask(Wish::DeskCertificate));
    EXPECT_EQ(answers_, 4);
}

TEST_F(KeeperServerTest, NobodyElseGetsAnything) {
    const auto keeper = serve({.desk = other_, .world = other_});
    for (const auto wish : {Wish::PlayerCode, Wish::WorldPlace, Wish::DeskCertificate,
                            Wish::WorldCertificate}) {
        EXPECT_FALSE(ask(wish));
    }
    EXPECT_EQ(answers_, 0);
}

TEST_F(KeeperServerTest, AnswersNothingThatItDoesNotKnow) {
    const auto keeper = serve({.desk = me_, .world = me_});
    for (const auto wish : {0, 5, 255}) {
        std::string bytes(KeeperRequest::kBytes, '\0');
        bytes.front() = static_cast<char>(wish);
        EXPECT_EQ(send(bytes), "") << wish;
    }
    EXPECT_EQ(answers_, 0);
}

TEST_F(KeeperServerTest, WhoeverSaysNothingHoldsTheOthersUpOnlyForAMoment) {
    const auto keeper = serve({.desk = me_, .world = me_});
    std::list<net::Socket> silent;
    for (auto count = 0; count < 3; ++count) {
        silent.push_back(LocalSocket::connect(path()));
    }
    EXPECT_TRUE(ask(Wish::PlayerCode));
    EXPECT_EQ(send("too short"), "");
    EXPECT_TRUE(ask(Wish::PlayerCode));
}

TEST_F(KeeperServerTest, TakesThePlaceOfASocketButNotOfAFile) {
    { const auto earlier = LocalSocket::listen(path()); }
    EXPECT_TRUE(std::filesystem::is_socket(path()));
    {
        const auto keeper = serve({.desk = me_, .world = me_});
        EXPECT_TRUE(ask(Wish::PlayerCode));
    }
    EXPECT_FALSE(ask(Wish::PlayerCode)) << "nobody is there";
    std::filesystem::remove(path());
    std::filesystem::create_directory(path());
    EXPECT_THROW(static_cast<void>(LocalSocket::listen(path())), std::runtime_error);
}

}  // namespace
}  // namespace vw::nexus
