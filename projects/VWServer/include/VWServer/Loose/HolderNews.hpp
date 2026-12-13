#pragma once

#include <VWLoose/Holding/Hold.hpp>
#include <VWSchemas/objects/LooseNews_generated.h>

#include <span>
#include <vector>

namespace vw::server {

/// Finds out which things were taken or let go since the last look.
class HolderNews {
public:
    /// `holds` in the order of the things.
    void look(std::span<const loose::Hold> holds);
    [[nodiscard]] std::span<const wire::LooseHolder> changed() const { return changed_; }

    [[nodiscard]] static wire::LooseHolder row_of(const loose::Hold& hold);
    [[nodiscard]] static wire::LooseHolder nobody_has(physics::BodyId thing);

private:
    std::vector<wire::LooseHolder> last_;
    std::vector<wire::LooseHolder> changed_;
};

}  // namespace vw::server
