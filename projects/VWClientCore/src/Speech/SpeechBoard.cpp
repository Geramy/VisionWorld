#include <VWClientCore/Speech/SpeechBoard.hpp>

#include <utility>

namespace vw::client {

void SpeechBoard::update(std::vector<Remark> remarks, TimePoint now) {
    for (auto& remark : remarks) {
        const auto speaker = remark.speaker;
        speeches_.insert_or_assign(speaker, Speech{std::move(remark)});
    }
    std::erase_if(speeches_, [&](const auto& entry) { return entry.second.is_over(now); });
}

}  // namespace vw::client
