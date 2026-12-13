#include <VWClient/Look/AvatarEditorBridge.hpp>

#include <VWClient/Look/FigureDisplayBridge.hpp>
#include <VWClientCore/Look/LookEditor.hpp>
#include <VWClientCore/Look/LookWords.hpp>
#include <VWClientCore/Look/Wardrobe.hpp>

#include <cstdlib>
#include <optional>
#include <string>

using vw::avatar::AvatarLook;
using vw::avatar::LookSlot;
using vw::client::LookEditor;
using vw::client::LookLink;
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
        _canUndo = editor.can_undo();
        _isChanged = editor.is_changed();
    }
    return self;
}

@end

@implementation VWAvatarEditor {
    std::shared_ptr<vw::client::DressingRoom> _room;
    std::shared_ptr<LookLink> _looks;
    /// What the editor takes to be saved. Null for someone who has never chosen.
    LookLink::Look _saved;
    std::optional<Wardrobe> _wardrobe;
    std::optional<LookEditor> _editor;
}

- (instancetype)initWithRoom:(std::shared_ptr<vw::client::DressingRoom>)room
                       looks:(std::shared_ptr<LookLink>)looks {
    if (self = [super init]) {
        _room = std::move(room);
        _looks = std::move(looks);
    }
    return self;
}

- (BOOL)begin {
    const auto people = _room->people();
    if (people == nullptr || people->empty()) {
        return NO;
    }
    _wardrobe.emplace(people);
    // It may have changed on another headset since.
    const auto own = _looks->own();
    if (!_editor || (own != nullptr && (_saved == nullptr || *own != *_saved))) {
        _saved = own;
        const auto saved = own == nullptr ? AvatarLook{} : *own;
        // A newcomer begins as one of the people in the portraits, in the same colors.
        const auto newcomer = [&] { return Wardrobe::with_person({}, [self anybody].person()); };
        _editor.emplace(saved, _wardrobe->colors(saved).empty() ? newcomer() : saved);
    }
    [self show];
    return YES;
}

- (void)end {
    _room->hide();
}

- (BOOL)wearsHands {
    return _room->wears_hands();
}

- (NSArray<NSString*>*)people {
    NSMutableArray<NSString*>* names = [NSMutableArray array];
    if (_wardrobe) {
        for (const auto& person : _wardrobe->people()) {
            [names addObject:@(person.name.c_str())];
        }
    }
    return names;
}

- (nullable VWLookState*)state {
    return _editor ? [[VWLookState alloc] initWithEditor:*_editor wardrobe:*_wardrobe] : nil;
}

- (void)choosePerson:(NSString*)person {
    [self change:Wardrobe::with_person(_editor->look(), person.UTF8String)];
}

- (void)chooseClothes:(uint32_t)number {
    [self change:Wardrobe::with_clothes(_editor->look(), vw::avatar::LookItemId{number})];
}

- (void)chooseColor:(uint32_t)color part:(NSInteger)part {
    [self change:Wardrobe::with_color(_editor->look(), static_cast<LookSlot>(part), color)];
}

- (void)slide:(NSInteger)number to:(float)amount isDragging:(BOOL)isDragging {
    auto look = _editor->look();
    look.set_slider(static_cast<vw::avatar::LookSlider>(number), amount);
    _editor->change(std::move(look), isDragging);
    [self show];
}

- (void)surprise {
    [self change:[self anybody]];
}

- (void)undo {
    _editor->undo();
    [self show];
}

- (void)reset {
    _editor->reset();
    [self show];
}

- (void)cancel {
    _editor->cancel();
    [self show];
}

- (void)save {
    _saved = std::make_shared<const AvatarLook>(_editor->save());
    _looks->save(_saved);
}

- (BOOL)hasChosen {
    return _looks->own() != nullptr;
}

- (VWFigureDisplay*)displayIn:(CAMetalLayer*)layer {
    return [[VWFigureDisplay alloc] initWithLayer:layer room:_room];
}

- (NSString*)reach {
    return @(vw::client::LookWords::reach(_looks->reach()));
}

- (void)turnBy:(float)angle {
    _room->turn(angle);
}

- (AvatarLook)anybody {
    return _wardrobe->surprise(static_cast<std::uint64_t>(arc4random()));
}

- (void)change:(AvatarLook)look {
    _editor->change(std::move(look));
    [self show];
}

- (void)show {
    _room->show(std::make_shared<const AvatarLook>(_editor->look()));
}

@end
