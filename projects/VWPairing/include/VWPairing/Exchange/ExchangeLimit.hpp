#pragma once

namespace vw::pairing {

/// How many exchanges a page allows until the person opens it again. Each of them gives a
/// stranger one guess among a million.
class ExchangeLimit {
public:
    static constexpr int kMost = 3;

    void page_opened() { used_ = 0; }
    [[nodiscard]] bool allows_one() const { return used_ < kMost; }
    void use() { ++used_; }

private:
    int used_ = 0;
};

}  // namespace vw::pairing
