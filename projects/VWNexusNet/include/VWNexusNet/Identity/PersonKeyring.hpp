#pragma once

#include <VWNexusNet/Identity/PersonSecret.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace vw::nexus {

/// Keeps the secret of the person who uses this app in a store that all their headsets
/// share. A second headset may make a secret before the first one's has arrived there.
/// So none is ever replaced, and everyone uses the oldest.
///
/// Store provides, and throws std::runtime_error when it is locked:
///   std::map<std::string, std::vector<std::uint8_t>> read_all();
///   void add(const std::string& name, std::span<const std::uint8_t> bytes);
template <typename Store>
class PersonKeyring {
public:
    explicit PersonKeyring(Store& store) : store_(store) {}

    /// `now_ms` since 1970 tells which one is older.
    [[nodiscard]] PersonSecret load_or_create(std::uint64_t now_ms) {
        const auto secrets = read();
        if (!secrets.empty()) {
            return secrets.begin()->second;
        }
        const auto secret = PersonSecret::random();
        store_.add(name_for(now_ms), secret.bytes());
        return secret;
    }

    /// From now on they are the person whose code they typed, on all their headsets.
    void restore(const PersonSecret& secret) {
        const auto secrets = read();
        if (secrets.empty() || secrets.begin()->second != secret) {
            const auto oldest = secrets.empty() ? kFirst : secrets.begin()->first;
            store_.add(name_for(oldest - 1), secret.bytes());
        }
    }

private:
    static constexpr std::size_t kDigits = 13;
    static constexpr std::uint64_t kFirst = 1'000'000'000'000;

    [[nodiscard]] static std::string name_for(std::uint64_t made_at_ms) {
        const auto digits = std::to_string(made_at_ms);
        return std::string(kDigits - std::min(kDigits, digits.size()), '0') + digits;
    }

    /// By when they were made. Leaves out what is none.
    [[nodiscard]] std::map<std::uint64_t, PersonSecret> read() {
        std::map<std::uint64_t, PersonSecret> secrets;
        for (const auto& [name, bytes] : store_.read_all()) {
            PersonSecret::Bytes secret;
            const auto is_digit = [](char letter) { return letter >= '0' && letter <= '9'; };
            const auto is_name = name.size() == kDigits && std::ranges::all_of(name, is_digit);
            if (is_name && bytes.size() == secret.size()) {
                std::ranges::copy(bytes, secret.begin());
                secrets.emplace(std::stoull(name), PersonSecret{secret});
            }
        }
        return secrets;
    }

    Store& store_;
};

}  // namespace vw::nexus
