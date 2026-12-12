#include <VWStorage/Postgres/Rows.hpp>

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <cstring>

namespace vw::storage {

std::int64_t Rows::changed() const {
    return std::strtoll(PQcmdTuples(result_.get()), nullptr, 10);
}

std::int64_t Rows::integer(int row, int column) const {
    std::uint64_t value = 0;
    const auto all = bytes(row, column);
    // The highest byte comes first, and its highest bit is the sign.
    if (!all.empty() && (std::to_integer<unsigned>(all.front()) & 0x80U) != 0 && all.size() > 1) {
        value = ~std::uint64_t{0};
    }
    for (const auto byte : all) {
        value = value << 8U | std::to_integer<std::uint64_t>(byte);
    }
    return static_cast<std::int64_t>(value);
}

float Rows::real(int row, int column) const {
    return std::bit_cast<float>(static_cast<std::uint32_t>(integer(row, column)));
}

std::string Rows::text(int row, int column) const {
    const auto all = bytes(row, column);
    return {reinterpret_cast<const char*>(all.data()), all.size()};
}

std::array<std::uint8_t, 32> Rows::key(int row, int column) const {
    std::array<std::uint8_t, 32> key{};
    const auto all = bytes(row, column);
    std::memcpy(key.data(), all.data(), std::min(all.size(), key.size()));
    return key;
}

ByteView Rows::bytes(int row, int column) const {
    return {reinterpret_cast<const std::byte*>(PQgetvalue(result_.get(), row, column)),
            static_cast<std::size_t>(PQgetlength(result_.get(), row, column))};
}

}  // namespace vw::storage
