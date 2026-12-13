#include <VWPublicWorld/Person/TestPerson.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::publicworld {
namespace {

TEST(TestPersonTest, WhoeverKnowsTheSecretIsThePerson) {
    const auto person = TestPerson::random();
    EXPECT_TRUE(TestPerson::is_good(person.proof()));
    EXPECT_EQ(TestPerson{person.secret()}.proof(), person.proof());
    EXPECT_NE(TestPerson::random().proof().person, person.proof().person);
}

TEST(TestPersonTest, ThePersonIsNotTheSecret) {
    const auto person = TestPerson::random();
    EXPECT_NE(person.proof().person.bytes, person.secret());
}

TEST(TestPersonTest, NobodyCanNameSomebodyElse) {
    const auto victim = TestPerson::random().proof();
    auto proof = TestPerson::random().proof();
    proof.person = victim.person;
    EXPECT_FALSE(TestPerson::is_good(proof));
    std::ranges::copy(victim.person.bytes, proof.signature.begin());
    EXPECT_FALSE(TestPerson::is_good(proof)) << "what others can know of them is not enough";
    EXPECT_FALSE(TestPerson::is_good(PersonProof{victim.person, {}}));
    EXPECT_FALSE(TestPerson::is_good(PersonProof{}));
    auto longer = victim;
    longer.signature.back() = 1;
    EXPECT_FALSE(TestPerson::is_good(longer));
}

}  // namespace
}  // namespace vw::publicworld
