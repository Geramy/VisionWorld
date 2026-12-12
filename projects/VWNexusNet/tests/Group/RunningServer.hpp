#pragma once

#include <VWNexusNet/Net/NexusTransport.hpp>

#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Transport/VWWorldProofPacket.hpp>
#include <VWShared/Packets/Transport/VWWorldQuestionPacket.hpp>

#include <atomic>
#include <chrono>
#include <functional>
#include <optional>
#include <thread>
#include <utility>

namespace vw::nexus::test {

/// Runs a transport on a thread of its own for as long as it lives. May answer the
/// question for a proof in any way, as a bad server would.
class RunningServer {
public:
    using Answer = std::function<std::optional<WorldProof>(const WorldQuestion&)>;

    explicit RunningServer(NexusTransport& transport, Answer answer = {})
        : answer_(std::move(answer)),
          thread_([this, &transport](const std::stop_token& stop) {
              while (!stop.stop_requested()) {
                  transport.poll([&](PeerId from, packets::Channel channel, ByteView frame) {
                      hear(transport, from, channel, frame);
                  });
                  transport.flush();
                  std::this_thread::sleep_for(std::chrono::milliseconds{5});
              }
          }) {}

    /// How many questions and other frames have come to it.
    [[nodiscard]] int questions() const { return questions_; }
    [[nodiscard]] int others() const { return others_; }

private:
    void hear(NexusTransport& transport, PeerId from, packets::Channel channel, ByteView frame) {
        using Dispatcher = packets::PacketDispatcher<packets::VWWorldQuestionPacket>;
        const auto result = Dispatcher::dispatch(channel, frame, [&](const auto& packet) {
            ++questions_;
            if (const auto proof = answer_ ? answer_(packet.question()) : std::nullopt) {
                transport.send(from, packets::VWWorldProofPacket{*proof});
            }
        });
        others_ += result == packets::DispatchResult::Handled ? 0 : 1;
    }

    Answer answer_;
    std::atomic<int> questions_ = 0;
    std::atomic<int> others_ = 0;
    std::jthread thread_;
};

}  // namespace vw::nexus::test
