#include "SlowGuests.hpp"

#include <VWNexusNet/Desk/DeskClient.hpp>
#include <VWNexusNet/Desk/DeskServer.hpp>
#include <VWNexusNet/Identity/OwnerCertificate.hpp>

#include <gtest/gtest.h>
#include <httplib.h>

#include <atomic>
#include <csignal>
#include <optional>

namespace vw::nexus {
namespace {

using Purpose = OwnerCertificate::Purpose;

using Clock = std::chrono::steady_clock;

class SlowGuestsTest : public ::testing::Test {
protected:
    SlowGuestsTest() {
        owner_.generate();
        // As the SDK does in every program that has a client of the network.
        std::signal(SIGPIPE, SIG_IGN);
    }

    void open(const DeskServer::Limits& limits) {
        open(desk_, limits);
    }
    void open(CodeDesk& desk, const DeskServer::Limits& limits) {
        const auto certificate = OwnerCertificate::make(
            owner_, PublicKey{owner_.public_key()}, Purpose::Desk, std::chrono::system_clock::now());
        server_.emplace(desk, owner_, certificate, DeskServer::Door{"127.0.0.1", 0}, limits);
    }

    [[nodiscard]] std::string ask() {
        return DeskClient::ask_for_invite(
            {"127.0.0.1", server_->port(), PublicKey{owner_.public_key()}}, kPatienceOfAnApp);
    }

    /// Whether the desk has closed all but `count` before `deadline`.
    static bool is_down_to(std::size_t count, const test::SlowGuests& guests,
                           Clock::time_point deadline) {
        while (guests.count_open() > count) {
            if (Clock::now() > deadline) {
                return false;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
        return true;
    }

    static constexpr std::chrono::seconds kPatienceOfAnApp{2};
    static constexpr std::chrono::seconds kLong{60};

    lnsdk::Identity owner_;
    CodeDesk desk_{[] { return std::optional<std::string>{"12345678"}; }, {}};
    std::optional<DeskServer> server_;
};

TEST_F(SlowGuestsTest, AnAppGetsItsCodeWhileTheyAreThere) {
    open({256, 256, 1'000, kLong});
    const test::SlowGuests guests{server_->port(), 100};
    EXPECT_EQ(ask(), "12345678");
    EXPECT_EQ(guests.count_open(), 100U);
}

TEST_F(SlowGuestsTest, TheyGoWhenTheirTimeIsUpHoweverBusyTheyAre) {
    constexpr std::chrono::seconds kVisit{1};
    open({256, 256, 1'000, kVisit});
    const auto started_at = Clock::now();
    const test::SlowGuests guests{server_->port(), 20};
    EXPECT_TRUE(is_down_to(0, guests, started_at + 5 * kVisit));
    EXPECT_GE(Clock::now() - started_at, kVisit);
}

TEST_F(SlowGuestsTest, OneAddressGetsOnlySoManyPlaces) {
    open({256, 8, 1'000, kLong});
    const test::SlowGuests guests{server_->port(), 50};
    EXPECT_TRUE(is_down_to(8, guests, Clock::now() + std::chrono::seconds{5}));
    EXPECT_EQ(guests.count_open(), 8U);
    // Not even those who share the address with them are kept out.
    EXPECT_EQ(ask(), "12345678");
}

TEST_F(SlowGuestsTest, TheyMakeRoomWhenTheDeskIsFull) {
    open({8, 256, 1'000, kLong});
    const test::SlowGuests guests{server_->port(), 50};
    EXPECT_TRUE(is_down_to(8, guests, Clock::now() + std::chrono::seconds{5}));
    EXPECT_EQ(ask(), "12345678");
}

TEST_F(SlowGuestsTest, OneAddressCannotComeTooOften) {
    open({256, 256, 5, kLong});
    const test::SlowGuests guests{server_->port(), 50};
    EXPECT_TRUE(is_down_to(5, guests, Clock::now() + std::chrono::seconds{5}));
    EXPECT_THROW(static_cast<void>(ask()), std::runtime_error);
}

TEST_F(SlowGuestsTest, NewcomersWaitForAPlaceInsteadOfBeingSentAway) {
    CodeDesk crowded{[] { return std::optional<std::string>{"12345678"}; },
                     {.places = 1, .places_of_each = 9, .crowded = 9, .time = std::chrono::seconds{1}}};
    open(crowded, {});
    EXPECT_EQ(ask(), "12345678");
    const auto started_at = Clock::now();
    EXPECT_EQ(ask(), "12345678");
    EXPECT_GE(Clock::now() - started_at, std::chrono::milliseconds{500});
}

TEST_F(SlowGuestsTest, ANetworkThatTakesLongHoldsNobodyElseUp) {
    std::atomic<bool> is_slow = true;
    CodeDesk slow{[&is_slow]() -> std::optional<std::string> {
                      while (is_slow) {
                          std::this_thread::sleep_for(std::chrono::milliseconds{10});
                      }
                      return "87654321";
                  },
                  {}};
    open(slow, {});
    std::jthread first{[this] { EXPECT_EQ(ask(), "87654321"); }};
    std::this_thread::sleep_for(std::chrono::milliseconds{200});
    auto client = httplib::SSLClient{"127.0.0.1", server_->port()};
    client.enable_server_certificate_verification(false);
    const auto answer = client.Get("/");
    is_slow = false;
    ASSERT_TRUE(answer);
    EXPECT_EQ(answer->status, 404);
}

}  // namespace
}  // namespace vw::nexus
