#include "../Office/OfficeFixture.hpp"

#include <VWLand/People/AdmissionRules.hpp>

namespace vw::land {
namespace {

PersonKey person_key(std::uint8_t number) { return {{number}}; }

class AdmissionRulesTest : public OfficeFixture {
protected:
    std::optional<Refusal> arrive(std::uint8_t key, std::uint8_t device, Time now = kNow) {
        const auto ticket = office_.operate(now, &OperatorCommands::admit,
                                            Arrival{person_key(key), DeviceKey{device}, name_});
        if (!ticket) {
            return ticket.refusal();
        }
        EXPECT_TRUE(office_.settle().front().outcome);
        return std::nullopt;
    }

    [[nodiscard]] const People& people() const { return office_.books().people; }
    [[nodiscard]] PersonId who(std::uint8_t key) const {
        return people().person_with(person_key(key)).value_or(PersonId{});
    }
    [[nodiscard]] PersonId holder(std::uint8_t device) const {
        return people().devices().find(DeviceKey{device})->person;
    }

    std::string name_ = "Ann";
};

TEST_F(AdmissionRulesTest, ThePersonKeyIsThePersonOnAnyDevice) {
    EXPECT_EQ(arrive(1, 10), std::nullopt);
    const auto person = who(1);
    ASSERT_NE(person, PersonId{});
    EXPECT_EQ(arrive(1, 11), std::nullopt) << "a new headset";
    EXPECT_EQ(who(1), person);
    EXPECT_EQ(people().devices_of(person).size(), 2U);

    EXPECT_EQ(arrive(2, 10), std::nullopt) << "the device alone does not make them the first";
    EXPECT_NE(who(2), person);
    EXPECT_EQ(holder(10), who(2)) << "it simply moves";
    EXPECT_EQ(people().devices_of(person), std::vector{DeviceKey{11}});
}

TEST_F(AdmissionRulesTest, AVisitIsWrittenDownOnceADay) {
    ASSERT_EQ(arrive(1, 10), std::nullopt);
    const auto is_worth_noting = [&](std::uint8_t key, std::uint8_t device, Time now) {
        return AdmissionRules{people(), now}.is_worth_noting(
            {person_key(key), DeviceKey{device}, name_});
    };
    EXPECT_FALSE(is_worth_noting(1, 10, kNow + std::chrono::hours{23}));
    EXPECT_TRUE(is_worth_noting(1, 10, kNow + std::chrono::hours{24}));
    EXPECT_TRUE(is_worth_noting(1, 11, kNow));
    EXPECT_TRUE(is_worth_noting(2, 10, kNow));
}

TEST_F(AdmissionRulesTest, ANewNameIsKept) {
    ASSERT_EQ(arrive(1, 10), std::nullopt);
    const auto person = who(1);
    name_ = "Anna";
    EXPECT_TRUE(AdmissionRules(people(), kNow).is_worth_noting({person_key(1), DeviceKey{10}, name_}));
    ASSERT_EQ(arrive(1, 10), std::nullopt);
    EXPECT_EQ(people().people().find(person)->name, "Anna");

    name_ = "A\nB";
    EXPECT_FALSE(AdmissionRules(people(), kNow).is_worth_noting({person_key(1), DeviceKey{10}, name_}));
    ASSERT_EQ(arrive(2, 20), std::nullopt) << "comes in without a name";
    EXPECT_EQ(people().people().find(who(2))->name, "");

    ASSERT_TRUE(operate(&OperatorCommands::suspend, person, std::optional{Term{}}));
    EXPECT_EQ(people().people().find(person)->name, "Anna");
}

TEST_F(AdmissionRulesTest, ManyReinstallsLockNobodyOut) {
    for (std::uint8_t i = 0; i < Device::kMaxPerPerson; ++i) {
        ASSERT_EQ(arrive(1, static_cast<std::uint8_t>(10 + i), kNow + std::chrono::hours{i}),
                  std::nullopt);
    }
    ASSERT_EQ(arrive(1, 10, kNow + std::chrono::hours{50}), std::nullopt) << "the first again";
    ASSERT_EQ(arrive(1, 99, kNow + std::chrono::hours{60}), std::nullopt);
    EXPECT_EQ(people().devices_of(who(1)).size(), Device::kMaxPerPerson);
    EXPECT_FALSE(people().devices().contains(DeviceKey{11})) << "not seen for longest";
    EXPECT_TRUE(people().devices().contains(DeviceKey{10}));
}

TEST_F(AdmissionRulesTest, ASuspendedPersonDoesNotComeBackAsAStranger) {
    ASSERT_EQ(arrive(1, 10), std::nullopt);
    ASSERT_EQ(arrive(2, 20), std::nullopt);
    const auto suspended = who(1);
    ASSERT_TRUE(operate(&OperatorCommands::suspend, suspended,
                        std::optional{Term{kNow + std::chrono::hours{1}}}));
    EXPECT_EQ(arrive(3, 10), Refusal::Suspended) << "a new key on the same headset";
    EXPECT_EQ(arrive(1, 11), std::nullopt) << "still known, also after a reinstall";
    EXPECT_TRUE(people().people().find(who(1))->is_suspended(kNow));

    EXPECT_FALSE(AdmissionRules(people(), kNow).is_worth_noting({person_key(2), DeviceKey{10}, name_}));
    EXPECT_EQ(arrive(2, 10), std::nullopt) << "others may use the headset";
    EXPECT_EQ(holder(10), suspended) << "but it stays written down";
    EXPECT_EQ(arrive(3, 10, kNow + std::chrono::hours{2}), std::nullopt) << "until it is over";
}

TEST_F(AdmissionRulesTest, AStolenKeyIsReplaced) {
    ASSERT_EQ(arrive(1, 10), std::nullopt);
    ASSERT_EQ(arrive(2, 20), std::nullopt);
    const auto person = who(1);
    EXPECT_EQ(operate(&OperatorCommands::replace_key, person, person_key(2)).refusal(),
              Refusal::Taken);
    ASSERT_TRUE(operate(&OperatorCommands::replace_key, person, person_key(9)));
    EXPECT_EQ(who(9), person);
    EXPECT_EQ(who(1), PersonId{}) << "the thief is a stranger";
}

TEST_F(AdmissionRulesTest, NothingIsLeftOfSomeoneWhoIsRemoved) {
    ASSERT_EQ(arrive(1, 10), std::nullopt);
    const auto person = who(1);
    ASSERT_TRUE(operate(&OperatorCommands::remove, person));
    EXPECT_EQ(people().identities().size(), 0U);
    EXPECT_EQ(people().devices().size(), 0U);
    EXPECT_TRUE(people().devices_of(person).empty());
}

}  // namespace
}  // namespace vw::land
