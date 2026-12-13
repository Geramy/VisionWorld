#pragma once

#include <VWClientCore/Speech/Speech.hpp>

#include <map>
#include <vector>

namespace vw::client {

/// What hangs above people's heads at the moment: the last thing that each has said.
class SpeechBoard {
public:
    /// Takes new remarks, oldest first, and forgets those whose time is over.
    void update(std::vector<Remark> remarks, TimePoint now);

    /// Null when nothing hangs there.
    [[nodiscard]] Speech* above(PlayerId player) {
        const auto found = speeches_.find(player);
        return found == speeches_.end() ? nullptr : &found->second;
    }
    [[nodiscard]] bool is_empty() const { return speeches_.empty(); }

private:
    std::map<PlayerId, Speech> speeches_;
};

}  // namespace vw::client
