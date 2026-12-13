#include <VWClient/Look/AvatarEditorBridge.hpp>

#include <VWClient/Look/FigureDisplayBridge.hpp>
#include <VWClient/Look/LookStateBridge.hpp>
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

- (LookLink::Look)shownLook {
    return _room->look();
}

- (void)wearPaintedSkin:(std::optional<vw::Sha256::Digest>)skin {
    // It takes a while to prepare a skin, and the page may be gone by then.
    if (_editor && _room->look() != nullptr) {
        auto look = _editor->look();
        look.set_painted_skin(std::move(skin));
        [self change:std::move(look)];
    }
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
