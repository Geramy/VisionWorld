#pragma once

#include <VWPairing/Keeping/Pair.hpp>

#include <vector>

namespace vw::pairing {

/// Where a device keeps its pairs.
template <typename Derived>
class IPairStore {
public:
    [[nodiscard]] std::vector<Pair> all() const { return self().do_all(); }
    /// False when it could not.
    [[nodiscard]] bool keep(const Pair& pair) { return self().do_keep(pair); }
    void remove(const Bytes32& name) { self().do_remove(name); }

private:
    friend Derived;
    IPairStore() = default;

    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
};

}  // namespace vw::pairing
