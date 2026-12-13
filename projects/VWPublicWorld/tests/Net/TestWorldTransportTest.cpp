#include <VWPublicWorld/Net/TestWorldTransport.hpp>

#include <gtest/gtest.h>

namespace vw::publicworld {
namespace {

/// A network with two machines: the server's own one, and another.
class TwoMachines : public net::ITransport<TwoMachines> {
public:
    TwoMachines() = default;
    void flush() {}

private:
    friend class net::ITransport<TwoMachines>;

    static bool do_send(PeerId, packets::Channel, const ByteBuffer&) { return true; }
    template <typename Handler>
    static std::size_t do_poll(Handler&) {
        return 0;
    }
    static std::vector<PeerId> do_take_arrived() { return {}; }
    static std::vector<PeerId> do_take_departed() { return {PeerId{2}}; }
    static std::size_t do_unsent_bytes(PeerId) { return 0; }
    static void do_drop(PeerId) {}
    static std::string do_origin_of(PeerId peer) {
        return peer == PeerId{1} ? "192.0.2.1" : "198.51.100.7";
    }
    static bool do_keeps_private(PeerId) { return false; }
    static std::optional<DeviceKey> do_device_of(PeerId) { return std::nullopt; }
    static std::optional<PersonProof> do_own_proof() { return std::nullopt; }
    static bool do_vouches_for(PeerId, const PersonProof&) { return false; }
};

class TestWorldTransportTest : public testing::Test {
protected:
    TestWorldTransport<TwoMachines> transport_{TwoMachines{}, "192.0.2.1"};
    PersonProof proof_ = TestPerson::random().proof();
};

TEST_F(TestWorldTransportTest, OnlyTheOwnBotsAreNotCounted) {
    EXPECT_EQ(transport_.origin_of(PeerId{1}), "");
    EXPECT_EQ(transport_.origin_of(PeerId{2}), "198.51.100.7");
}

TEST_F(TestWorldTransportTest, TakesOnlyThoseWhoKnowTheSecret) {
    EXPECT_FALSE(transport_.vouches_for(PeerId{2}, PersonProof{proof_.person, {}}));
    EXPECT_FALSE(transport_.device_of(PeerId{2}));
    EXPECT_TRUE(transport_.vouches_for(PeerId{2}, proof_));
    EXPECT_EQ(transport_.device_of(PeerId{2}), proof_.person.bytes);
    EXPECT_FALSE(transport_.device_of(PeerId{1}));
}

TEST_F(TestWorldTransportTest, ForgetsThoseWhoAreGone) {
    for (const auto peer : {PeerId{1}, PeerId{2}}) {
        EXPECT_TRUE(transport_.vouches_for(peer, proof_));
    }
    transport_.drop(PeerId{1});
    EXPECT_FALSE(transport_.device_of(PeerId{1}));
    EXPECT_EQ(transport_.take_departed().size(), 1U);
    EXPECT_FALSE(transport_.device_of(PeerId{2}));
}

}  // namespace
}  // namespace vw::publicworld
