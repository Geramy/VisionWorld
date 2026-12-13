#pragma once

#include <VWShared/Core/PersonProof.hpp>

#include <array>
#include <cstdint>

namespace vw::publicworld {

/// Who someone is in the public test world: whoever knows their secret. The secret goes
/// there unencrypted, so it must be good for nothing else.
class TestPerson {
public:
    using Secret = std::array<std::uint8_t, 32>;

    /// Someone nobody has been before.
    [[nodiscard]] static TestPerson random();
    explicit TestPerson(const Secret& secret) : secret_(secret) {}

    [[nodiscard]] const Secret& secret() const { return secret_; }

    /// Names a hash of the secret as the person, which others may know. Where a signature
    /// belongs stands the secret, which no other server than that of the test world takes.
    [[nodiscard]] PersonProof proof() const;
    [[nodiscard]] static bool is_good(const PersonProof& proof);

private:
    Secret secret_;
};

}  // namespace vw::publicworld
