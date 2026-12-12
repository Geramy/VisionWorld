#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

namespace vw::avatar {

/// A list that is read by id, and by name for scripts and files.
template <typename Id, typename Record, std::size_t Size>
class NamedTable {
public:
    static constexpr std::size_t kSize = Size;

    explicit constexpr NamedTable(const Record (&records)[Size]) : records_(records) {}

    [[nodiscard]] static constexpr std::size_t size() { return Size; }
    [[nodiscard]] static constexpr Id id_at(std::size_t index) { return static_cast<Id>(index); }

    [[nodiscard]] constexpr const Record& operator[](Id id) const {
        return records_[static_cast<std::size_t>(id)];
    }
    [[nodiscard]] constexpr std::string_view name_of(Id id) const { return (*this)[id].name; }

    /// Nothing when no entry has that name. Capital letters matter.
    [[nodiscard]] constexpr std::optional<Id> find(std::string_view name) const {
        for (std::size_t index = 0; index < Size; ++index) {
            if (records_[index].name == name) {
                return id_at(index);
            }
        }
        return std::nullopt;
    }

    [[nodiscard]] constexpr auto begin() const { return records_.begin(); }
    [[nodiscard]] constexpr auto end() const { return records_.end(); }

private:
    std::span<const Record, Size> records_;
};

template <typename Id, typename Record, std::size_t Size>
constexpr auto named_table(const Record (&records)[Size]) {
    return NamedTable<Id, Record, Size>{records};
}

}  // namespace vw::avatar
