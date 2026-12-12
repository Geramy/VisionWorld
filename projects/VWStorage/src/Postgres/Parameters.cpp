#include <VWStorage/Postgres/Parameters.hpp>

#include <array>
#include <cstdio>

namespace vw::storage {

void Parameters::add(float value) {
    // Nine digits give back exactly the same number.
    std::array<char, 32> text{};
    static_cast<void>(
        std::snprintf(text.data(), text.size(), "%.9g", static_cast<double>(value)));
    add_text(text.data());
}

void Parameters::add(ByteView value) {
    values_.push_back({.is_null = false,
                       .is_binary = true,
                       .bytes = {reinterpret_cast<const char*>(value.data()), value.size()}});
}

}  // namespace vw::storage
