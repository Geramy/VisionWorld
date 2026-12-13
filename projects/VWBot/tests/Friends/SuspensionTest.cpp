#include "../Story/StoryWorld.hpp"

#include <VWBot/Story/Storyteller.hpp>

#include <chrono>
#include <optional>
#include <thread>

namespace vw::bot {
namespace {

class SuspensionTest : public StoryWorld {
protected:
    SuspensionTest() { rules_.chat.time_between_orders = std::chrono::milliseconds{1}; }

    /// Returns whether the server has done it.
    bool carry_out(PersonId person, const std::optional<land::Term>& term) {
        mail_->order({.id = 1, .what = land::SuspendPerson{.person = person, .term = term}});
        for (int i = 0; i < 500 && !mail_->orders().empty(); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds{2});
            pass();
        }
        return mail_->orders().empty();
    }
};

TEST_F(SuspensionTest, SomeoneSuspendedHasToGoAndLearnsForHowLong) {
    const auto until = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()) +
                       std::chrono::days{3};
    const land::Term term{.until = until};
    EXPECT_FALSE(bob().known().door.suspension());
    ASSERT_TRUE(carry_out(Storyteller<Transport>::person_of(bob()), term));
    for (int i = 0; i < 60 && !ann().others().in_view().empty(); ++i) {
        pass();
    }
    EXPECT_TRUE(ann().others().in_view().empty()) << "Bob still stands there";

    open_doors();
    EXPECT_TRUE(ann().is_joined());
    EXPECT_FALSE(bob().is_joined());
    const bool is_told = kProtocolVersion >= packets::VWSuspendedPacket::kSinceVersion;
    EXPECT_EQ(bob().known().door.suspension(), is_told ? std::optional{term} : std::nullopt);
}

TEST_F(SuspensionTest, TheyComeInAgainOnceAllowed) {
    const auto person = Storyteller<Transport>::person_of(bob());
    ASSERT_TRUE(carry_out(person, land::Term{}));
    ASSERT_TRUE(carry_out(person, std::nullopt));
    start();
}

}  // namespace
}  // namespace vw::bot
