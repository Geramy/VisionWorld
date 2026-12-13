#include <VWPairing/Crypto/SystemCrypto.hpp>
#include <VWPairing/Service/GlassesService.hpp>
#include <VWPairing/Service/PhoneService.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <thread>

namespace vw::pairing {
namespace {

using namespace std::chrono_literals;

/// Keeps pairs as long as the test.
class MemoryStore : public IPairStore<MemoryStore> {
public:
    std::shared_ptr<std::vector<Pair>> kept = std::make_shared<std::vector<Pair>>();

    /// All copies of it, too.
    void refuses_to_keep() { *refuses_ = true; }

private:
    friend IPairStore<MemoryStore>;

    [[nodiscard]] std::vector<Pair> do_all() const { return *kept; }
    [[nodiscard]] bool do_keep(const Pair& pair) {
        if (*refuses_) {
            return false;
        }
        kept->push_back(pair);
        return true;
    }
    void do_remove(const Bytes32& name) {
        std::erase_if(*kept, [&](const auto& pair) { return pair.keys.name == name; });
    }

    std::shared_ptr<bool> refuses_ = std::make_shared<bool>(false);
};

const SystemCrypto kCrypto;
using Phone = PhoneService<SystemCrypto, MemoryStore>;
using Asking = PhonePairing<SystemCrypto>::State;

/// Both services with real sockets and the system's Bonjour, on this machine.
class ServiceTest : public testing::Test {
protected:
    void SetUp() override {
        if (HomeAddress::all().empty()) {
            GTEST_SKIP() << "no network";
        }
    }

    /// Does not ask again after a yes, as some answers are given only once.
    template <typename Done>
    bool run_until(Done done) {
        for (int i = 0; i < 1500; ++i) {
            if (done()) {
                return true;
            }
            now_ += 0.01;
            glasses_.advance(now_, 1);
            // It waits for the glasses while it connects.
            std::jthread other{[this](const std::stop_token& stop) {
                while (!stop.stop_requested()) {
                    glasses_.advance(now_, 1);
                    std::this_thread::sleep_for(1ms);
                }
            }};
            phone_.advance(now_, 1);
        }
        return done();
    }

    void pair_up() {
        glasses_.open_page(now_);
        phone_.open_page();
        ASSERT_TRUE(run_until([&] { return phone_.begin(now_) == PhoneRefusal::None; }));
        ASSERT_TRUE(run_until([&] {
            return glasses_.number() && phone_.pairing()->state() == Asking::AskingForNumber;
        }));
        ASSERT_EQ(phone_.type(*glasses_.number(), now_), PhonePairing<SystemCrypto>::Typed::Right);
        run_until([i = 0]() mutable { return ++i > 5; });
        glasses_.answer(true, now_);
        ASSERT_TRUE(run_until([&] { return phone_.take_paired(); }));
    }

    double now_ = 0.0;
    MemoryStore on_glasses_;
    MemoryStore on_phone_;
    using AllGlasses = GlassesService<SystemCrypto, MemoryStore>;
    std::optional<AllGlasses> app_on_glasses_{std::in_place, kCrypto, on_glasses_};
    AllGlasses& glasses_ = *app_on_glasses_;
    Phone phone_{kCrypto, on_phone_, DeviceKind::Phone};
};

TEST_F(ServiceTest, NoPortWithoutNeed) {
    EXPECT_EQ(glasses_.port(), 0);
    glasses_.open_page(now_);
    EXPECT_NE(glasses_.port(), 0);
    glasses_.close_page(now_);
    EXPECT_EQ(glasses_.port(), 0);
}

TEST_F(ServiceTest, PairsConnectsAndForgets) {
    pair_up();
    ASSERT_EQ(on_phone_.kept->size(), 1U);
    ASSERT_EQ(on_glasses_.kept->size(), 1U);
    EXPECT_EQ(on_phone_.kept->front().keys, on_glasses_.kept->front().keys);
    EXPECT_FALSE(glasses_.is_page_open());

    const auto name = on_glasses_.kept->front().keys.name;
    ASSERT_TRUE(run_until([&] { return phone_.is_connected() && glasses_.is_connected(name); }));
    EXPECT_EQ(phone_.sighting(), Glasses::Own);
    EXPECT_EQ(glasses_.end(), ExchangeEnd::Paired);
    EXPECT_EQ(phone_.news().end, ExchangeEnd::Paired);

    glasses_.remove(name, now_);
    EXPECT_FALSE(glasses_.is_connected(name));
    EXPECT_EQ(glasses_.port(), 0);
    EXPECT_TRUE(run_until([&] { return on_phone_.kept->empty(); })) << "the only phone, so the port closes";
    EXPECT_EQ(glasses_.end(), ExchangeEnd::None) << "nobody may read that they are still paired";
    EXPECT_EQ(phone_.news().end, ExchangeEnd::None);
}

TEST_F(ServiceTest, ConnectsAgainAfterTheAppOnTheGlassesStartsAnew) {
    pair_up();
    const auto name = on_glasses_.kept->front().keys.name;
    ASSERT_TRUE(run_until([&] { return phone_.is_connected() && glasses_.is_connected(name); }));
    app_on_glasses_.emplace(kCrypto, on_glasses_);
    EXPECT_NE(glasses_.port(), 0);
    EXPECT_FALSE(glasses_.is_connected(name));
    EXPECT_TRUE(run_until([&] { return phone_.is_connected() && glasses_.is_connected(name); }));
}

TEST_F(ServiceTest, ThePhoneCanEndItToo) {
    pair_up();
    const auto name = on_phone_.kept->front().keys.name;
    ASSERT_TRUE(run_until([&] { return phone_.is_connected() && glasses_.is_connected(name); }));
    phone_.remove(name);
    EXPECT_EQ(phone_.news().end, ExchangeEnd::None);
    EXPECT_TRUE(run_until([&] { return on_glasses_.kept->empty(); }));
    EXPECT_EQ(glasses_.end(), ExchangeEnd::None);
}

TEST_F(ServiceTest, CarriesWhatBothSay) {
    std::vector<GlassesDoor<SystemCrypto>::News> at_glasses;
    std::vector<std::optional<GlassesWord>> at_phone;
    glasses_.set_listener([&](const auto& news) { at_glasses.push_back(news); });
    phone_.set_listener([&](const auto& word) { at_phone.push_back(word); });
    pair_up();
    const auto name = on_glasses_.kept->front().keys.name;
    ASSERT_TRUE(run_until([&] { return phone_.is_connected() && !at_glasses.empty(); }));
    EXPECT_EQ(at_glasses[0].phone, name);
    EXPECT_FALSE(at_glasses[0].word) << "it has just come";

    const std::string most(TextLimits::kField, 'x');
    glasses_.tell(name, FieldWord{.label = std::string(TextLimits::kLabel, 'l'), .text = most});
    phone_.tell(TypeWord{{1, 2, 3}, most});
    ASSERT_TRUE(run_until([&] { return at_glasses.size() == 2 && at_phone.size() == 1; }));
    ASSERT_TRUE(at_phone[0] && std::holds_alternative<FieldWord>(*at_phone[0]));
    EXPECT_EQ(std::get<FieldWord>(*at_phone[0]).text, most);
    ASSERT_TRUE(at_glasses[1].word && std::holds_alternative<TypeWord>(*at_glasses[1].word));
    EXPECT_EQ(std::get<TypeWord>(*at_glasses[1].word).text, most);

    glasses_.remove(name, now_);
    phone_.tell(OpenWord{1});
    ASSERT_TRUE(run_until([&] { return at_phone.size() == 2; }));
    EXPECT_FALSE(at_phone[1]) << "the glasses are gone";
    EXPECT_EQ(at_glasses.size(), 2U);
}

TEST_F(ServiceTest, ThreeTriesCloseThePage) {
    glasses_.open_page(now_);
    phone_.open_page();
    for (int i = 0; i < 3; ++i) {
        ASSERT_TRUE(run_until([&] { return phone_.begin(now_) == PhoneRefusal::None; }));
        ASSERT_TRUE(run_until([&] { return glasses_.number().has_value(); }));
        EXPECT_NE(glasses_.port(), 0);
        glasses_.answer(false, now_);
        ASSERT_TRUE(run_until([&] { return phone_.pairing() == nullptr; }));
    }
    run_until([i = 0]() mutable { return ++i > 5; });
    EXPECT_EQ(glasses_.port(), 0);
    EXPECT_EQ(glasses_.end(), ExchangeEnd::Declined);
    EXPECT_NE(phone_.begin(now_), PhoneRefusal::None);
    EXPECT_TRUE(run_until([&] { return phone_.begin(now_) == PhoneRefusal::NoGlasses; }))
        << "the system takes a moment to withdraw the announcement";
}

TEST_F(ServiceTest, SaysWhenThePairIsNotKept) {
    on_glasses_.refuses_to_keep();
    pair_up();
    EXPECT_EQ(glasses_.end(), ExchangeEnd::NotKept);
    EXPECT_TRUE(glasses_.pairs().empty());
}

}  // namespace
}  // namespace vw::pairing
