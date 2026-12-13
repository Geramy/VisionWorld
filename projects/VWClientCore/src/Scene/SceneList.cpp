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

void SceneList::fill(Cell cell, std::span<const SceneThing> things) {
    auto& entry = entry_of(cell);
    set_blocks(entry, (things.size() + ThingBlock::kThings - 1) / ThingBlock::kThings);
    for (const auto block : entry.blocks) {
        blocks_[block].fill(things, models_, ++fill_count_);
        things = things.subspan(std::min(things.size(), ThingBlock::kThings));
    }
}

void SceneList::change(Cell cell, std::span<const SceneThing> things) {
    auto& entry = entry_of(cell);
    set_blocks(entry, (things.size() + ThingBlock::kThings - 1) / ThingBlock::kThings);
    for (const auto number : entry.blocks) {
        auto& block = blocks_[number];
        const auto its = things.first(std::min(things.size(), ThingBlock::kThings));
        if (block.holds(its)) {
            for (std::size_t place = 0; place < its.size(); ++place) {
                block.hide(place, false, ++fill_count_);
            }
        } else {
            block.fill(its, models_, ++fill_count_);
        }
        things = things.subspan(its.size());
    }
}

void SceneList::hide(Cell cell, std::size_t place, bool is_hidden) {
    const auto& entry = entry_of(cell);
    blocks_[entry.blocks[place / ThingBlock::kThings]].hide(place % ThingBlock::kThings, is_hidden, ++fill_count_);
}

void SceneList::remove(Cell cell) {
    set_blocks(entry_of(cell), 0);
    place(cell, {});
    free_cells_.push_back(cell);
}

void SceneList::set_blocks(CellEntry& entry, std::size_t count) {
    while (entry.blocks.size() > count) {
        blocks_[entry.blocks.back()].empty();
        free_blocks_.push_back(entry.blocks.back());
        entry.blocks.pop_back();
    }
    while (entry.blocks.size() < count) {
        if (free_blocks_.empty()) {
            // Not twice as many, as each of them takes some time to make.
            constexpr std::size_t kMore = 16;
            make_room((blocks_.size() + kMore) * ThingBlock::kThings);
        }
        entry.blocks.push_back(free_blocks_.back());
        free_blocks_.pop_back();
    }
}

void SceneList::make_room(std::size_t things) {
    const auto before = blocks_.size();
    const auto count = (things + ThingBlock::kThings - 1) / ThingBlock::kThings;
    blocks_.resize(count);
    free_blocks_.reserve(count);
    for (auto block = count; block > before; --block) {
        free_blocks_.push_back(static_cast<std::uint32_t>(block - 1));
    }
    partly_.reserve(count * ThingBlock::kThings);
    // More than that happens only where every second thing of a block is another model.
    constexpr std::size_t kUsualRuns = 24;
    seen_.reserve(count * kUsualRuns);
}

void SceneList::sort_cells(const SceneView& view) {
    looked_.clear();
    for (std::uint32_t cell = 0; cell < cells_.size(); ++cell) {
        if (!cells_[cell].blocks.empty()) {
            const auto sight = view.from(cells_[cell].stand);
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
    partly_.clear();
    sort_cells(view);
    for (const auto& [metres_squared, cell, sight] : looked_) {
        for (const auto number : cells_[cell].blocks) {
            auto& block = blocks_[number];
            const auto seen = block.seen_from(sight);
            if (seen == ThingBlock::View::Outside) {
                continue;
            }
            block.stand_at(sight.stand);
            if (seen == ThingBlock::View::Partly) {
                add_seen(number, block.choice(sight, models_), sight);
            } else {
                add_seen(number, block.choice(sight, models_));
            }
        }
    }
    form_groups();
}

void SceneList::add_seen(std::uint32_t number, const ThingChoice& choice) {
    for (const auto& run : choice.runs()) {
        of_mesh_[run.mesh] += run.count;
        seen_.push_back({choice.places().data() + run.first, run.count, number, run.mesh});
    }
}

void SceneList::add_seen(std::uint32_t number, const ThingChoice& choice, const CellSight& sight) {
    ThingBlock::Marks marks;
    blocks_[number].mark_seen(sight, marks);
    for (const auto& run : choice.runs()) {
        const auto before = partly_.size();
        for (const auto place : std::span{choice.places()}.subspan(run.first, run.count)) {
            if (marks[place] != 0) {
                partly_.push_back(place);
            }
        }
        if (const auto count = partly_.size() - before; count != 0) {
            of_mesh_[run.mesh] += count;
            seen_.push_back({partly_.data() + before, static_cast<std::uint32_t>(count), number, run.mesh});
        }
    }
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
    count_ = first;
}

void SceneList::write(std::span<SceneInstance> out) {
    for (const auto& group : groups_) {
        of_mesh_[models_.mesh(group.model, static_cast<std::uint8_t>(group.level))] = group.first;
    }
    for (const auto& [places, count, number, mesh] : seen_) {
        const auto& block = blocks_[number];
        auto* next = &out[of_mesh_[mesh]];
        of_mesh_[mesh] += count;
        for (const auto place : std::span{places, count}) {
            *next++ = block.instance(place);
        }
    }
}

}  // namespace vw::client
