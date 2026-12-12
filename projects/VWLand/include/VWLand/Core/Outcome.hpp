#pragma once

#include <VWShared/Land/Refusal.hpp>

#include <utility>
#include <variant>

namespace vw::land {

/// What a request leads to, or why it was refused.
template <typename T>
class [[nodiscard]] Outcome {
public:
    Outcome(T value) : result_(std::move(value)) {}
    Outcome(Refusal refusal) : result_(refusal) {}

    [[nodiscard]] explicit operator bool() const { return std::holds_alternative<T>(result_); }

    [[nodiscard]] const T& operator*() const { return std::get<T>(result_); }
    [[nodiscard]] T& operator*() { return std::get<T>(result_); }
    [[nodiscard]] const T* operator->() const { return &std::get<T>(result_); }
    [[nodiscard]] T* operator->() { return &std::get<T>(result_); }

    /// Only when there is no value.
    [[nodiscard]] Refusal refusal() const { return std::get<Refusal>(result_); }

private:
    std::variant<T, Refusal> result_;
};

}  // namespace vw::land
