#include <VWClientCore/Net/SocketVisitor.hpp>

#include <gtest/gtest.h>

#include <string>

namespace vw::client {
namespace {

TEST(SocketVisitorTest, ANameIsAlwaysTheSamePersonAndProvesNothing) {
    const auto ada = SocketVisitor::claim_of("Ada");
    ASSERT_TRUE(ada);
    EXPECT_EQ(ada, SocketVisitor::claim_of("Ada"));
    EXPECT_NE(ada->person, SocketVisitor::claim_of("Bo")->person);
    EXPECT_EQ(ada->signature, PersonProof{}.signature);
    EXPECT_TRUE(SocketVisitor::claim_of(std::string(100, 'a')));
}

TEST(SocketVisitorTest, WithoutANameThePlayerIsAGuest) {
    EXPECT_EQ(SocketVisitor::claim_of(""), std::nullopt);
}

}  // namespace
}  // namespace vw::client
