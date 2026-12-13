#include <VWClient/Look/LookStateBridge.hpp>

#include <VWClientCore/Look/LookWords.hpp>

#include <string>

using vw::avatar::AvatarLook;
using vw::avatar::LookSlot;
using vw::client::LookEditor;
using vw::client::Wardrobe;

@implementation VWColorChoice

- (instancetype)initWithColors:(const Wardrobe::Colors&)colors {
    if (self = [super init]) {
        _part = static_cast<NSInteger>(colors.slot);
        _title = @(vw::client::LookWords::title(colors.slot));
        NSMutableArray<NSNumber*>* offered = [NSMutableArray array];
        for (const auto color : colors.offered) {
            [offered addObject:@(color)];
        }
        _colors = offered;
        _chosen = @(colors.chosen);
        _isOfClothes = colors.slot != LookSlot::Skin && colors.slot != LookSlot::Hair && colors.slot != LookSlot::Eyes;
    }
    return self;
}

@end

@implementation VWClothesChoice

- (instancetype)initWithClothes:(const Wardrobe::Clothes&)clothes {
    if (self = [super init]) {
        _number = static_cast<std::uint32_t>(clothes.number);
        _title = @(std::string{clothes.title}.c_str());
        _areWorn = clothes.are_worn;
    }
    return self;
}

@end

@implementation VWLookSlider

- (instancetype)initWithSlider:(vw::avatar::LookSlider)slider look:(const AvatarLook&)look {
    if (self = [super init]) {
        const auto& record = vw::avatar::Skeleton::kSliders[slider];
        _number = static_cast<NSInteger>(slider);
        _title = @(vw::client::LookWords::title(slider));
        _low = @(std::string{record.low}.c_str());
        _high = @(std::string{record.high}.c_str());
        _lowest = record.lowest;
        _amount = look.slider(slider);
    }
    return self;
}

@end

@implementation VWSliderGroup

- (instancetype)initWithGroup:(const vw::client::SliderGroup&)group look:(const AvatarLook&)look {
    if (self = [super init]) {
        _title = @(group.title);
        _isOfFace = group.is_of_face;
        NSMutableArray<VWLookSlider*>* sliders = [NSMutableArray array];
        for (const auto slider : group.sliders) {
            [sliders addObject:[[VWLookSlider alloc] initWithSlider:slider look:look]];
        }
        _sliders = sliders;
    }
    return self;
}

@end

@implementation VWLookState

- (instancetype)initWithEditor:(const LookEditor&)editor wardrobe:(const Wardrobe&)wardrobe {
    if (self = [super init]) {
        _person = @(editor.look().person().c_str());
        NSMutableArray<VWColorChoice*>* choices = [NSMutableArray array];
        for (const auto& colors : wardrobe.colors(editor.look())) {
            [choices addObject:[[VWColorChoice alloc] initWithColors:colors]];
        }
        _choices = choices;
        NSMutableArray<VWClothesChoice*>* clothes = [NSMutableArray array];
        for (const auto& set : wardrobe.clothes(editor.look())) {
            [clothes addObject:[[VWClothesChoice alloc] initWithClothes:set]];
        }
        _clothes = clothes;
        NSMutableArray<VWSliderGroup*>* groups = [NSMutableArray array];
        for (const auto& group : wardrobe.sliders(editor.look())) {
            [groups addObject:[[VWSliderGroup alloc] initWithGroup:group look:editor.look()]];
        }
        _sliderGroups = groups;
        _wearsPaintedSkin = editor.look().painted_skin().has_value();
        _canUndo = editor.can_undo();
        _isChanged = editor.is_changed();
    }
    return self;
}

@end
