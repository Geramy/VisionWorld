#include <VWPhysics/Broadphase/NeighboursJob.hpp>

#include <array>

namespace vw::physics {
namespace {

/// Collects pairs, so that the threads seldom meet at the common counter.
class Basket {
public:
    explicit Basket(const NeighboursJob& job) : job_(job) {}

    void add(const Pair& pair) {
        pairs_[count_++] = pair;
        if (count_ == pairs_.size()) {
            empty();
        }
    }
    void empty() {
        const auto first = job_.used.fetch_add(count_, std::memory_order_relaxed);
        for (std::uint32_t i = 0; i < count_ && first + i < job_.room.size(); ++i) {
            job_.room[first + i] = pairs_[i];
        }
        count_ = 0;
    }

private:
    const NeighboursJob& job_;
    std::array<Pair, 64> pairs_;
    std::uint32_t count_ = 0;
};

}  // namespace

void NeighboursJob::work(const Share& share) const {
    Basket basket{*this};
    for (auto i = share.first; i < share.last; ++i) {
        const auto slot = movers[i];
        const auto& body = bodies[slot];
        tree.each_meeting(tree.bounds_of(body.leaf), [&](std::uint32_t other) {
            const auto& found = bodies[other];
            if (other == slot || !(body.is_free() || found.is_free())) {
                return;
            }
            const bool is_first = body.card.body < found.card.body;
            Pair pair;
            pair.key = Pair::key_of(body.card.body, found.card.body);
            pair.a = is_first ? slot : other;
            pair.b = is_first ? other : slot;
            basket.add(pair);
        });
    }
    basket.empty();
}

}  // namespace vw::physics
