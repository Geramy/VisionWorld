#include <VWShared/Net/DatagramBatch.hpp>

#include <VWShared/Net/UdpSocket.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <map>
#include <string>
#include <vector>

namespace vw::net {
namespace {

ByteBuffer bytes_of(const std::string& text) {
    const auto bytes = std::as_bytes(std::span{text});
    return {bytes.begin(), bytes.end()};
}

class DatagramBatchTest : public testing::Test {
protected:
    struct Listener {
        UdpSocket socket = UdpSocket::bound_to(SocketAddress::resolve("127.0.0.1", 0).front());
        std::vector<std::string> heard;

        [[nodiscard]] SocketAddress address() const {
            return SocketAddress::resolve("127.0.0.1", socket.port()).front();
        }
        std::vector<std::string>& listen(std::size_t expected) {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{5};
            while (heard.size() < expected && std::chrono::steady_clock::now() < deadline) {
                socket.wait(std::chrono::milliseconds{5});
                take();
            }
            take();
            return heard;
        }
        void take() {
            socket.receive([this](const auto&, ByteView bytes) {
                heard.emplace_back(reinterpret_cast<const char*>(bytes.data()), bytes.size());
            });
        }
    };

    void queue(const Listener& to, const std::string& text) {
        sender_.queue(to.address(), bytes_of(text.substr(0, 1)), bytes_of(text.substr(1)));
    }

    UdpSocket sender_ = UdpSocket::bound_to(SocketAddress::resolve("127.0.0.1", 0).front());
};

TEST_F(DatagramBatchTest, NothingLeavesBeforeItsTime) {
    Listener one;
    sender_.flush();
    queue(one, "hello");
    one.socket.wait(std::chrono::milliseconds{20});
    EXPECT_TRUE(one.listen(0).empty());
    sender_.flush();
    sender_.flush();
    EXPECT_EQ(one.listen(1), (std::vector<std::string>{"hello"})) << "and only once";
}

/// Whatever sizes follow each other, each datagram arrives as it was, in its order.
TEST_F(DatagramBatchTest, EachStaysOneAndInItsOrder) {
    constexpr auto kMost = packets::kMaxDatagramBytes;
    std::vector<Listener> people(5);
    std::map<std::size_t, std::vector<std::string>> expected;
    const std::vector<std::size_t> sizes{kMost, kMost, 530, kMost, 1, 2, 2, 2, 1, kMost, kMost - 1, 1, 1, 700, 900};
    for (std::size_t i = 0; i < sizes.size(); ++i) {
        for (std::size_t person = 0; person < people.size(); ++person) {
            const std::string text(sizes[(i + person) % sizes.size()], static_cast<char>('a' + i));
            queue(people[person], text);
            expected[person].push_back(text);
        }
    }
    sender_.flush();
    for (std::size_t person = 0; person < people.size(); ++person) {
        EXPECT_EQ(people[person].listen(sizes.size()), expected[person]) << person;
    }
}

TEST_F(DatagramBatchTest, ManyForOneAndOneForMany) {
    Listener one;
    for (int i = 0; i < 300; ++i) {
        queue(one, std::string(100, static_cast<char>('a' + i % 26)));
    }
    sender_.flush();
    EXPECT_EQ(one.listen(300).size(), 300U);

    std::vector<Listener> people(200);
    for (const auto& person : people) {
        queue(person, "to you");
    }
    sender_.flush();
    for (auto& person : people) {
        EXPECT_EQ(person.listen(1), (std::vector<std::string>{"to you"}));
    }
}

/// Every step sends a batch, also while the one before still leaves.
TEST_F(DatagramBatchTest, BatchesLeaveInTheirOrder) {
    Listener one;
    std::vector<std::string> expected;
    for (int batch = 0; batch < 20; ++batch) {
        for (int i = 0; i < 40; ++i) {
            expected.push_back(std::to_string(batch * 100 + i) + std::string(static_cast<std::size_t>(i % 3), '.'));
            queue(one, expected.back());
        }
        sender_.flush();
    }
    EXPECT_EQ(one.listen(expected.size()), expected);
}

TEST_F(DatagramBatchTest, WhatWaitsLeavesBeforeTheSocketCloses) {
    Listener one;
    {
        auto sender = UdpSocket::bound_to(SocketAddress::resolve("127.0.0.1", 0).front());
        for (int i = 0; i < 100; ++i) {
            sender.queue(one.address(), bytes_of("a"), bytes_of("b"));
        }
        sender.flush();
    }
    EXPECT_EQ(one.listen(100).size(), 100U);
}

/// One address that nobody can reach must not take the others with it.
TEST_F(DatagramBatchTest, WhatCannotLeaveHoldsNobodyUp) {
    Listener one;
    Listener two;
    const auto nowhere = SocketAddress::resolve("127.0.0.1", 0).front();
    queue(one, "a");
    sender_.queue(nowhere, bytes_of("x"), bytes_of("y"));
    sender_.queue(nowhere, bytes_of("x"), bytes_of("y"));
    sender_.queue(nowhere, bytes_of("x"), ByteBuffer(70'000));
    queue(two, "b");
    queue(one, "c");
    sender_.flush();
    EXPECT_EQ(one.listen(2), (std::vector<std::string>{"a", "c"}));
    EXPECT_EQ(two.listen(1), (std::vector<std::string>{"b"}));
    queue(one, "d");
    queue(one, "e");
    sender_.flush();
    EXPECT_EQ(one.listen(4).size(), 4U);
}

}  // namespace
}  // namespace vw::net
