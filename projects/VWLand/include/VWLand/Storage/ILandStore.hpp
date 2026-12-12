#pragma once

#include <VWLand/Storage/LandChanges.hpp>
#include <VWLand/Storage/Saving.hpp>

#include <cstdint>
#include <optional>

namespace vw::land {

/// CRTP base of what keeps land when the server stops. Derived provides:
///   std::optional<LandChanges> do_load(std::uint16_t server);
///   Saving do_save(const LandChanges& changes);
/// Both may take long, so they do not belong on the thread of the world's tick.
template <typename Derived>
class ILandStore {
public:
    /// Everything there is, without the log, as the changes that make it from
    /// nothing. `last_id` is the one that this server stored. Empty on failure.
    [[nodiscard]] std::optional<LandChanges> load(std::uint16_t server) {
        return self().do_load(server);
    }

    /// Keeps all of the changes or none. After `Unreachable`, the next call must
    /// bring the same changes.
    [[nodiscard]] Saving save(const LandChanges& changes) { return self().do_save(changes); }

protected:
    ILandStore() = default;
    ~ILandStore() = default;
    ILandStore(const ILandStore&) = default;
    ILandStore& operator=(const ILandStore&) = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
};

}  // namespace vw::land
