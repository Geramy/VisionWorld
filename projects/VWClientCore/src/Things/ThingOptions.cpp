#include <VWClientCore/Things/ThingOptions.hpp>

#include <VWClientCore/Things/ThingWords.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace vw::client {
namespace {

using things::Material;

struct MaterialWords {
    Material material;
    const char* name;
    const char* symbol;
};
constexpr std::array kMaterialWords{MaterialWords{Material::Stone, "Stone", "mountain.2"},
                                    MaterialWords{Material::Wood, "Wood", "tree"},
                                    MaterialWords{Material::Metal, "Metal", "wrench.adjustable"},
                                    MaterialWords{Material::Glass, "Glass", "wineglass"},
                                    MaterialWords{Material::Rubber, "Rubber", "circle.circle"},
                                    MaterialWords{Material::Ice, "Ice", "snowflake"},
                                    MaterialWords{Material::Cloth, "Cloth", "tshirt"}};
static_assert(kMaterialWords.size() == things::kMaterials.size());

struct ColorWords {
    std::uint32_t color;
    const char* name;
};
constexpr std::array kColorWords{
    ColorWords{things::ThingForm::kWhite, "As it is"}, ColorWords{0xD9'3A'32, "Red"},
    ColorWords{0xF0'8A'24, "Orange"},                  ColorWords{0xF4'CF'3A, "Yellow"},
    ColorWords{0x4C'A6'4C, "Green"},                   ColorWords{0x3B'6F'D4, "Blue"},
    ColorWords{0x8A'4F'C4, "Purple"},                  ColorWords{0xEE'8F'B5, "Pink"},
    ColorWords{0x7A'4E'2D, "Brown"},                   ColorWords{0x3A'3A'3E, "Black"}};

bool may(const Target& target, land::Action action) {
    return target.land && target.land->facts.actions.contains(action);
}

bool may_reform(const Target& target) {
    return target.is_own_thing && may(target, land::Action::Build);
}

/// What somebody imported looks as its maker made it.
bool may_repaint(const Target& target) { return target.has_material && may_reform(target); }

bool may_move(const Target& target) {
    return may_reform(target) || (!target.is_own_thing && may(target, land::Action::MoveObjects));
}

bool may_send_home(const Target& target) {
    return !target.is_own_thing && may(target, land::Action::Manage);
}

using Applies = bool (*)(const Target&);

Option grip_option(const char* id, const char* name, const char* symbol, GripWay way,
                   Applies applies, ThingDesk& desk) {
    return {.id = id,
            .name = name,
            .symbol = symbol,
            .place = OptionPlace::First,
            .applies = applies,
            .act = [&desk, way](const Target& target) { desk.take(target.thing, way); }};
}

Option material_option(ThingDesk& desk) {
    return {.id = "thing-material",
            .name = "Material",
            .symbol = "square.stack.3d.up",
            .applies = may_repaint,
            .steps = [&desk](const Target&) {
                std::vector<Option> steps;
                for (const auto& [material, name, symbol] : kMaterialWords) {
                    steps.push_back({.id = std::string{"material-"} + name,
                                     .name = name,
                                     .symbol = symbol,
                                     .act = [&desk, material](const Target& target) {
                                         desk.reform(target.thing, [material](auto& form) {
                                             form.material = material;
                                         });
                                     }});
                }
                return steps;
            }};
}

Option color_option(ThingDesk& desk) {
    return {.id = "thing-color",
            .name = "Colour",
            .symbol = "paintpalette",
            .applies = may_repaint,
            .steps = [&desk](const Target&) {
                std::vector<Option> steps;
                for (const auto& [color, name] : kColorWords) {
                    steps.push_back({.id = std::string{"color-"} + name,
                                     .name = name,
                                     .symbol = "paintbrush",
                                     .act = [&desk, color](const Target& target) {
                                         desk.reform(target.thing,
                                                     [color](auto& form) { form.color = color; });
                                     }});
                }
                return steps;
            }};
}

Option physics_option(ThingDesk& desk) {
    struct Mode {
        things::Hold hold;
        const char* id;
        const char* name;
        const char* symbol;
    };
    constexpr std::array kModes{
        Mode{things::Hold::Fixed, "physics-solid", "Solid", "cube.fill"},
        Mode{things::Hold::Loose, "physics-physical", "Physical", "figure.fall"},
        Mode{things::Hold::Phantom, "physics-phantom", "Walk through", "cube.transparent"}};
    return {.id = "thing-physics",
            .name = "Physics",
            .symbol = "atom",
            .applies = may_reform,
            .steps = [&desk, kModes](const Target& target) {
                std::vector<Option> steps;
                for (const auto& mode : kModes) {
                    steps.push_back({.id = mode.id,
                                     .name = mode.name,
                                     .symbol = mode.symbol,
                                     .act = [&desk, hold = mode.hold](const Target& t) {
                                         desk.set_hold(t.thing, hold);
                                     }});
                }
                const bool next = !target.is_interactable;
                steps.push_back({.id = next ? "physics-interactable-on" : "physics-interactable-off",
                                 .name = next ? "Make interactable" : "Lock interaction",
                                 .symbol = next ? "hand.raised" : "hand.raised.slash",
                                 .act = [&desk, next](const Target& t) {
                                     desk.set_interactable(t.thing, next);
                                 }});
                return steps;
            }};
}

Option build_option(ThingDesk& desk) {
    return {.id = "build",
            .name = "Build here",
            .symbol = "hammer",
            .applies = [](const Target& target) { return may(target, land::Action::Build); },
            .steps = [&desk](const Target&) {
                std::vector<Option> steps;
                for (const auto& [shape, name, symbol] : kShapeWords) {
                    steps.push_back({.id = "build-" + std::string{name},
                                     .name = std::string{name},
                                     .symbol = std::string{symbol},
                                     .act = [&desk, shape](const Target& target) {
                                         desk.place(target.place, target.land->facts.city, {.shape = shape});
                                     }});
                }
                return steps;
            }};
}

Option remove_option(const char* id, const char* name, const char* symbol, Applies applies,
                     ThingDesk& desk) {
    return {.id = id,
            .name = name,
            .symbol = symbol,
            .place = OptionPlace::Owner,
            .applies = applies,
            .act = [&desk](const Target& target) { desk.remove(target.thing); }};
}

}  // namespace

void ThingOptions::add(OptionList& options, ThingDesk& desk,
                       std::function<void(ThingId)> open_script,
                       std::function<void(ThingId)> open_edit,
                       std::function<void(ThingId, std::uint32_t, std::string)> click_part) {
    options.add(Ability::Ground, build_option(desk));
    if (click_part) {
        options.add(Ability::Thing,
                    {.id = "thing-interact",
                     .name = "Interact",
                     .symbol = "hand.tap",
                     .place = OptionPlace::First,
                     .applies = [](const Target&) { return true; },
                     .act = [click = std::move(click_part)](const Target& target) {
                         click(target.thing, target.part_id, target.part_name);
                     }});
    }
    if (open_edit) {
        options.add(Ability::Thing,
                    {.id = "thing-edit",
                     .name = "Edit",
                     .symbol = "slider.horizontal.3",
                     .place = OptionPlace::First,
                     .applies = [](const Target&) { return true; },
                     .act = [open = std::move(open_edit)](const Target& target) {
                         open(target.thing);
                     }});
    }
    options.add(Ability::Thing, grip_option("thing-move", "Move", "move.3d", GripWay::Move,
                                            may_move, desk));
    options.add(Ability::Thing, grip_option("thing-turn", "Turn", "arrow.triangle.2.circlepath",
                                            GripWay::Turn, may_move, desk));
    options.add(Ability::Thing, grip_option("thing-size", "Size",
                                            "arrow.up.left.and.arrow.down.right", GripWay::Size,
                                            may_reform, desk));
    options.add(Ability::Thing, material_option(desk));
    options.add(Ability::Thing, color_option(desk));
    options.add(Ability::Thing, physics_option(desk));
    if (open_script) {
        options.add(Ability::Thing,
                    {.id = "thing-script",
                     .name = "Script",
                     .symbol = "chevron.left.forwardslash.chevron.right",
                     .applies = may_reform,
                     .act = [open = std::move(open_script)](const Target& target) {
                         open(target.thing);
                     }});
    }
    options.add(Ability::Thing,
                remove_option("thing-remove", "Take it away", "trash",
                              [](const Target& target) { return target.is_own_thing; }, desk));
    options.add(Ability::Thing, remove_option("thing-send-home", "Send it to its owner",
                                              "shippingbox", may_send_home, desk));
}

}  // namespace vw::client
