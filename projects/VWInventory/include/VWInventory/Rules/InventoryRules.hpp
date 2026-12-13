#pragma once

#include <VWInventory/Rules/InventoryEdits.hpp>
#include <VWInventory/Rules/InventoryLimits.hpp>
#include <VWInventory/Tree/EntryTree.hpp>
#include <VWLand/Core/IdSource.hpp>
#include <VWLand/Core/Outcome.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace vw::inventory {

/// What people may do with what they have. Each function only works out what would change,
/// or why it is refused; keeping it is up to others. Entries that lie in others that are
/// named too go along with those.
class InventoryRules {
public:
    using Result = land::Outcome<InventoryEdits>;
    using Ids = std::vector<EntryId>;

    /// What a request starts from: whose inventory it is, when, and how it is now.
    struct Base {
        const EntryTree& tree;
        land::IdSource& ids;
        PersonId owner{};
        land::Time now{};
        InventoryLimits limits{};
    };

    explicit InventoryRules(const Base& base) : base_(base) {}

    /// The new entry is the only one in the changes.
    [[nodiscard]] Result make_folder(EntryId folder, const std::string& name) const;
    /// Puts something new that the owner made into a folder. See ContentCheck.
    [[nodiscard]] Result keep(EntryId folder, EntryKind kind, const std::string& name,
                              const ByteBuffer& content) const;
    [[nodiscard]] Result write(EntryId item, const ByteBuffer& content) const;
    [[nodiscard]] Result rename(EntryId id, const std::string& name) const;

    /// Into the trash it throws them away, and out of the trash it brings them back.
    [[nodiscard]] Result move(const Ids& ids, EntryId folder) const;
    /// Refused when anything in it may not be copied. Where a name is taken, the copy gets
    /// a number.
    [[nodiscard]] Result copy(const Ids& ids, EntryId folder) const;
    /// Within folders, it goes for everything as far as the owner has these rights.
    [[nodiscard]] Result let_next_owner(const Ids& ids, Rights rights) const;

    [[nodiscard]] Result throw_away(const Ids& ids) const;
    /// Back to where they were, or if that is gone to where their kind belongs.
    [[nodiscard]] Result restore(const Ids& ids) const;
    /// For good, and only from the trash.
    [[nodiscard]] Result remove(const Ids& ids) const;
    [[nodiscard]] Result empty_trash() const;

    /// The owner keeps theirs only when all of it may be copied.
    [[nodiscard]] Result give(const Ids& ids, PersonId receiver) const;
    /// Puts a gift where its kinds belong, with the rights that the giver left.
    [[nodiscard]] Result take(const Gift& gift) const;
    [[nodiscard]] Result refuse(const Gift& gift) const;

private:
    /// Those that do not lie in another one of them. Refused unless all exist and the owner
    /// may move them.
    [[nodiscard]] land::Outcome<Ids> outermost(const Ids& ids) const;
    /// Why `levels` more levels of folders cannot be put into it.
    [[nodiscard]] std::optional<land::Refusal> refusal_of(EntryId folder, std::size_t levels) const;
    [[nodiscard]] Result put(EntryId folder, EntryKind kind, const std::string& name) const;
    [[nodiscard]] EntryId way_back_of(const Entry& entry) const;
    [[nodiscard]] Result gone_for_good(const Ids& roots) const;

    Base base_;
};

}  // namespace vw::inventory
