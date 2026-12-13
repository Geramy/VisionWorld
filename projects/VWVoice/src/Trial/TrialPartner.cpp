#include <VWVoice/Trial/TrialPartner.hpp>

#include <VWShared/Packets/Core/PacketSets.hpp>

#include <algorithm>
#include <array>
#include <span>
#include <utility>

namespace vw::voice {

TrialPartner::TrialPartner(std::shared_ptr<net::PeerStreet> street)
    : link_(kPartner, std::move(street)) {
    const std::array player{net::Neighbour{.player = kPlayer, .endpoint = {}, .local_endpoints = {}}};
    link_.link_with(player);
}

void TrialPartner::say(std::vector<float> sound) {
    sentence_ = std::move(sound);
    said_ = 0;
    due_.reset();
    talker_.emplace(++stream_);
}

void TrialPartner::set_repeats(bool repeats) {
    repeats_ = repeats;
    memory_.clear();
    heard_stream_.reset();
}

void TrialPartner::step(TimePoint now) {
    link_.poll([&](PlayerId, ByteView frame) {
        packets::PacketDispatcher<packets::VWVoicePacket>::dispatch(
            packets::Channel::Unreliable, frame, [&](const packets::VWVoicePacket& packet) {
                if (repeats_) {
                    memory_.push_back({now, packet});
                }
            });
    });
    if (is_speaking()) {
        speak(now);
    } else {
        repeat(now);
    }
}

void TrialPartner::speak(TimePoint now) {
    for (due_ = due_.value_or(now); is_speaking() && *due_ <= now; *due_ += kStep) {
        const auto left = std::span{sentence_}.subspan(said_);
        const auto next = left.first(std::min(left.size(), kStepSamples));
        talker_->add(next, [this](const auto& packet) { link_.send(kPlayer, packet); });
        said_ += next.size();
    }
}

void TrialPartner::repeat(TimePoint now) {
    for (; !memory_.empty() && memory_.front().heard_at + kRepeatsAfter <= now;
         memory_.pop_front()) {
        const auto& heard = memory_.front().packet;
        if (heard_stream_ != heard.frame().stream()) {
            heard_stream_ = heard.frame().stream();
            ++stream_;
        }
        const wire::VoiceFrame frame{heard.frame().step(), stream_, heard.frame().begins()};
        link_.send(kPlayer, packets::VWVoicePacket{
                                frame, ByteBuffer{heard.sound().begin(), heard.sound().end()}});
    }
}

}  // namespace vw::voice
