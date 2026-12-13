#pragma once

#include <VWShared/Neighbours/IPeerLink.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>
#include <VWVoice/Codec/Loudness.hpp>
#include <VWVoice/Exchange/SampleRing.hpp>
#include <VWVoice/People/Conversation.hpp>
#include <VWVoice/People/Talker.hpp>

#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace vw::voice {

/// One player's side of all voices: sends what the microphone hears to the neighbours and
/// gathers what they say. It has no thread of its own; step() is to be called every few
/// milliseconds. Unless it says otherwise, every function may be called by any thread.
template <typename Link>
    requires std::derived_from<Link, net::IPeerLink<Link>>
class VoiceExchange {
public:
    explicit VoiceExchange(Link link) : link_(std::move(link)) {}

    /// For the thread of the microphone, which may write at any time.
    [[nodiscard]] SampleRing& microphone() { return microphone_; }
    /// For the thread that plays sound and for what shows who speaks. To silence somebody
    /// use set_muted() here.
    [[nodiscard]] const Conversation& conversation() const { return conversation_; }
    /// Only the thread that plays sound may call this.
    void play(std::size_t seat, std::span<float> out, TimePoint now) {
        conversation_.play(seat, out, now);
    }

    void set_neighbours(std::vector<net::Neighbour> neighbours) {
        const std::scoped_lock lock{mutex_};
        neighbours_ = std::move(neighbours);
        link_.link_with(neighbours_);
        conversation_.set_neighbours(neighbours_);
    }

    void set_muted(PlayerId player, bool is_muted) {
        const std::scoped_lock lock{mutex_};
        conversation_.set_muted(player, is_muted);
    }

    /// Off in the beginning. While it is off, nothing that the microphone hears is sent or
    /// kept.
    void switch_microphone(bool is_on) {
        const std::scoped_lock lock{mutex_};
        if (is_on != talker_.has_value()) {
            talker_ = is_on ? std::optional<Talker>{std::in_place, ++stream_} : std::nullopt;
            microphone_loudness_ = 0.0F;
        }
    }

    [[nodiscard]] bool is_speaking() const {
        const std::scoped_lock lock{mutex_};
        return talker_ && talker_->is_speaking();
    }

    /// How loud the microphone is at this moment, from 0 to 1, and 0 while it is off.
    [[nodiscard]] float microphone_loudness() const {
        return microphone_loudness_.load(std::memory_order_relaxed);
    }
    /// How many packets one's own voice has filled, for each neighbour.
    [[nodiscard]] std::uint64_t packets_spoken() const {
        return packets_spoken_.load(std::memory_order_relaxed);
    }

    void step(TimePoint now) {
        const std::scoped_lock lock{mutex_};
        link_.poll([&](PlayerId from, ByteView frame) {
            packets::PeerDispatcher::dispatch(packets::Channel::Unreliable, frame,
                                              [&](const packets::VWVoicePacket& packet) {
                                                  conversation_.hear(from, packet, now);
                                              });
        });
        StepSound sound;
        while (const auto count = microphone_.read(sound)) {
            if (talker_) {
                const auto heard = std::span{sound}.first(count);
                microphone_loudness_.store(loudness_of(heard), std::memory_order_relaxed);
                talker_->add(heard, [this](const auto& packet) {
                    packets_spoken_.fetch_add(1, std::memory_order_relaxed);
                    for (const auto& neighbour : neighbours_) {
                        link_.send(neighbour.player, packet);
                    }
                });
            }
        }
    }

private:
    mutable std::mutex mutex_;
    Link link_;
    std::vector<net::Neighbour> neighbours_;
    /// There while the microphone is on.
    std::optional<Talker> talker_;
    std::uint8_t stream_ = 0;

    std::atomic<float> microphone_loudness_{0.0F};
    std::atomic<std::uint64_t> packets_spoken_{0};
    SampleRing microphone_;
    Conversation conversation_;
};

}  // namespace vw::voice
