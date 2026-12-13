#include <VWPhysics/Bodies/SlotBook.hpp>

namespace vw::physics {

std::size_t SlotBook::home_of(BodyId body) const {
    constexpr std::uint64_t kGolden = 0x9E37'79B9'7F4A'7C15;
    const auto mixed = static_cast<std::uint64_t>(body) * kGolden;
    return static_cast<std::size_t>(mixed >> 32U) & (entries_.size() - 1);
}

std::uint32_t SlotBook::find(BodyId body) const {
    if (entries_.empty()) {
        return kNone;
    }
    for (auto i = home_of(body);; i = (i + 1) & (entries_.size() - 1)) {
        const auto& entry = entries_[i];
        if (entry.slot == kNone || entry.body == body) {
            return entry.slot;
        }
    }
}

void SlotBook::insert(const Entry& entry) {
    auto i = home_of(entry.body);
    while (entries_[i].slot != kNone) {
        i = (i + 1) & (entries_.size() - 1);
    }
    entries_[i] = entry;
}

void SlotBook::add(BodyId body, std::uint32_t slot) {
    if (2 * (count_ + 1) > entries_.size()) {
        constexpr std::size_t kFirst = 64;
        auto old = std::move(entries_);
        entries_.assign(old.empty() ? kFirst : 2 * old.size(), {});
        for (const auto& entry : old) {
            if (entry.slot != kNone) {
                insert(entry);
            }
        }
    }
    insert({body, slot});
    ++count_;
}

void SlotBook::remove(BodyId body) {
    if (find(body) == kNone) {
        return;
    }
    const auto mask = entries_.size() - 1;
    auto hole = home_of(body);
    while (entries_[hole].body != body || entries_[hole].slot == kNone) {
        hole = (hole + 1) & mask;
    }
    // Whatever was pushed on by the one that leaves moves back.
    for (auto i = (hole + 1) & mask; entries_[i].slot != kNone; i = (i + 1) & mask) {
        const auto home = home_of(entries_[i].body);
        if (((i - home) & mask) >= ((i - hole) & mask)) {
            entries_[hole] = entries_[i];
            hole = i;
        }
    }
    entries_[hole] = {};
    --count_;
}

}  // namespace vw::physics
