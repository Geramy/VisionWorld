#include <VWClientCore/Scene/SceneList.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {

SceneList::Cell SceneList::add() {
    if (free_cells_.empty()) {
        cells_.emplace_back();
        free_cells_.reserve(cells_.capacity());
        looked_.reserve(cells_.capacity());
        return Cell{static_cast<std::uint32_t>(cells_.size() - 1)};
    }
    const auto cell = free_cells_.back();
    free_cells_.pop_back();
    return cell;
}

void SceneList::fill(Cell cell, const wire::WorldPosition& corner,
                     std::span<const SceneThing> things) {
    auto& entry = cells_[static_cast<std::uint32_t>(cell)];
    entry.corner = corner;
    set_blocks(entry, (things.size() + ThingBlock::kThings - 1) / ThingBlock::kThings);
    for (const auto block : entry.blocks) {
        blocks_[block].fill(things, models_);
        things = things.subspan(std::min(things.size(), ThingBlock::kThings));
    }
}

void SceneList::hide(Cell cell, std::size_t place, bool is_hidden) {
    const auto& entry = cells_[static_cast<std::uint32_t>(cell)];
    blocks_[entry.blocks[place / ThingBlock::kThings]].hide(place % ThingBlock::kThings, is_hidden);
}

void SceneList::remove(Cell cell) {
    set_blocks(cells_[static_cast<std::uint32_t>(cell)], 0);
    free_cells_.push_back(cell);
}

void SceneList::set_blocks(CellEntry& entry, std::size_t count) {
    while (entry.blocks.size() > count) {
        free_blocks_.push_back(entry.blocks.back());
        entry.blocks.pop_back();
    }
    while (entry.blocks.size() < count) {
        if (free_blocks_.empty()) {
            make_room(std::max<std::size_t>(blocks_.size() * 2, 1) * ThingBlock::kThings);
        }
        entry.blocks.push_back(free_blocks_.back());
        free_blocks_.pop_back();
    }
}

void SceneList::make_room(std::size_t things) {
    const auto before = blocks_.size();
    const auto count = (things + ThingBlock::kThings - 1) / ThingBlock::kThings;
    blocks_.resize(count);
    corners_.resize(count);
    free_blocks_.reserve(count);
    for (auto block = count; block > before; --block) {
        free_blocks_.push_back(static_cast<std::uint32_t>(block - 1));
    }
    seen_.reserve(count * ThingBlock::kThings);
}

void SceneList::sort_cells(const SceneView& view) {
    looked_.clear();
    for (std::uint32_t cell = 0; cell < cells_.size(); ++cell) {
        if (!cells_[cell].blocks.empty()) {
            const auto sight = view.from(cells_[cell].corner);
            const auto& middle = blocks_[cells_[cell].blocks.front()].middle();
            const auto way = middle - sight.viewer;
            looked_.push_back({way.x * way.x + way.y * way.y + way.z * way.z, cell, sight});
        }
    }
    std::ranges::sort(looked_, {}, [](const Looked& one) {
        return std::pair{one.metres_squared, one.cell};
    });
}

void SceneList::look(const SceneView& view) {
    of_mesh_.assign(models_.meshes().size(), 0);
    seen_.clear();
    ThingBlock::Places places;
    sort_cells(view);
    for (const auto& [metres_squared, cell, sight] : looked_) {
        for (const auto number : cells_[cell].blocks) {
            auto& block = blocks_[number];
            corners_[number] = sight.corner;
            const auto count = block.find_seen(sight, places);
            for (std::size_t i = 0; i < count; ++i) {
                const auto mesh = block.choose_mesh(places[i], sight, models_);
                ++of_mesh_[mesh];
                seen_.push_back({number, mesh, places[i]});
            }
        }
    }
    form_groups();
}

void SceneList::form_groups() {
    groups_.clear();
    groups_.reserve(of_mesh_.size());
    std::size_t first = 0;
    for (const auto mesh : models_.in_drawing_order()) {
        if (const auto count = of_mesh_[mesh]; count != 0) {
            const auto [model, level] = models_.meshes()[mesh];
            groups_.push_back({model, level, first, count});
            first += count;
        }
    }
}

void SceneList::write(std::span<SceneInstance> out) {
    for (const auto& group : groups_) {
        of_mesh_[models_.mesh(group.model, static_cast<std::uint8_t>(group.level))] = group.first;
    }
    for (const auto& [block, mesh, place] : seen_) {
        out[of_mesh_[mesh]++] = blocks_[block].instance(place, corners_[block]);
    }
}

}  // namespace vw::client
