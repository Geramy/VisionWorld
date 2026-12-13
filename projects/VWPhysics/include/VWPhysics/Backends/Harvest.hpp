#pragma once

#include <VWPhysics/Backends/SpareThreads.hpp>

#include <cstddef>
#include <vector>

namespace vw::physics {

/// Lets all threads look through something and collects what they find in the order in
/// which one thread alone would have found it.
template <typename Item>
class Harvest {
public:
    /// Calls `look(share, found)` for pieces of `units`. Each piece writes at the end of
    /// `found`, and all of it gets to the end of `out`.
    template <typename Look>
    void gather(const SpareThreads& threads, std::size_t units, std::vector<Item>& out,
                const Look& look) {
        if (threads.count() == 1 || units <= kPiece) {
            look(Share{0, units}, out);
            return;
        }
        baskets_.resize((units + kPiece - 1) / kPiece);
        threads.each(units, kPiece, [&](const Share& share) {
            auto& basket = baskets_[share.first / kPiece];
            basket.clear();
            look(share, basket);
        });
        for (const auto& basket : baskets_) {
            out.insert(out.end(), basket.begin(), basket.end());
        }
    }

private:
    static constexpr std::size_t kPiece = 512;

    /// One for each piece, kept for their room.
    std::vector<std::vector<Item>> baskets_;
};

}  // namespace vw::physics
