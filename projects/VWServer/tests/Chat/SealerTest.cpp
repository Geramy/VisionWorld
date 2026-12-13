#include <VWServer/Chat/Sealer.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

constexpr PersonId kReader{7};

class SealerTest : public testing::Test {
protected:
    SealerTest() { sealer_.seal(message_, kReader, now_); }

    [[nodiscard]] bool is_genuine(const chat::Message& message) {
        return sealer_.is_genuine(message, kReader, now_);
    }

    Sealer sealer_;
    TimePoint now_{std::chrono::hours{1}};
    chat::Message message_{.id = MessageId{1}, .audience = GroupId{2}, .from = PersonId{3},
                           .name = "Ann", .sent_at_ms = 4, .text = "Hello"};
};

TEST_F(SealerTest, NothingCanBeChanged) {
    EXPECT_TRUE(is_genuine(message_));
    EXPECT_FALSE(sealer_.is_genuine(message_, PersonId{8}, now_));
    auto other = message_;
    other.text = "Hello!";
    EXPECT_FALSE(is_genuine(other));
    other = message_;
    other.from = PersonId{9};
    EXPECT_FALSE(is_genuine(other));
    other = message_;
    other.audience = PersonId{2};
    EXPECT_FALSE(is_genuine(other));
    other = message_;
    other.sent_at_ms = 5;
    EXPECT_FALSE(is_genuine(other));
    other = message_;
    other.name = "AnnH";
    other.text = "ello";
    EXPECT_FALSE(is_genuine(other));
}

TEST_F(SealerTest, ASealLastsOneToTwoDays) {
    now_ += Sealer::kKeyLife;
    EXPECT_TRUE(is_genuine(message_));
    now_ += Sealer::kKeyLife - std::chrono::seconds{1};
    EXPECT_TRUE(is_genuine(message_));
    now_ += std::chrono::seconds{1};
    EXPECT_FALSE(is_genuine(message_));
}

TEST_F(SealerTest, AQuietWorldForgetsItsKeysToo) {
    now_ += 2 * Sealer::kKeyLife;
    EXPECT_FALSE(is_genuine(message_));
}

TEST_F(SealerTest, AnotherServerKnowsNothing) {
    Sealer other;
    EXPECT_FALSE(other.is_genuine(message_, kReader, now_));
}

}  // namespace
}  // namespace vw::server
