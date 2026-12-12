#pragma once

#include <LemonadeNexusSDK/Identity.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vw::nexus {

/// What makes someone the same person on every headset. Whoever has it owns their land,
/// so it never leaves their Keychain, except as a code that they write down.
class PersonSecret {
public:
    using Bytes = std::array<std::uint8_t, 16>;

    [[nodiscard]] static PersonSecret random();
    explicit PersonSecret(const Bytes& bytes) : bytes_(bytes) {}

    PersonSecret(const PersonSecret&) = default;
    PersonSecret& operator=(const PersonSecret&) = default;
    ~PersonSecret();

    /// Reads what code() wrote, however it is typed. Nothing when there is a mistake.
    [[nodiscard]] static std::optional<PersonSecret> from_code(std::string_view typed);
    /// Seven groups of four letters and digits.
    [[nodiscard]] std::string code() const;

    [[nodiscard]] const Bytes& bytes() const { return bytes_; }
    /// The key pair to sign with.
    [[nodiscard]] lnsdk::Identity key_pair() const;

    bool operator==(const PersonSecret&) const = default;

private:
    Bytes bytes_;
};

}  // namespace vw::nexus
