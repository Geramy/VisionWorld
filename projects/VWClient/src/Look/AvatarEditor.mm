#include <VWClient/Look/AvatarEditorBridge.hpp>

#include <VWClient/Look/SavedLook.hpp>
#include <VWClientCore/Look/LookEditor.hpp>
#include <VWClientCore/Look/LookWords.hpp>
#include <VWClientCore/Look/Wardrobe.hpp>

#include <cstdlib>
#include <optional>

using vw::avatar::AvatarLook;
using vw::avatar::LookSlot;
using vw::client::LookEditor;
using vw::client::LookLink;
using vw::client::SavedLook;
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
        _editor.emplace(saved, _wardrobe->colors(saved).empty() ? [self anybody] : saved);
    }
    [self show];
    return YES;
}

- (void)end {
    _room->hide();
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

- (void)chooseColor:(uint32_t)color part:(NSInteger)part {
    [self change:Wardrobe::with_color(_editor->look(), static_cast<LookSlot>(part), color)];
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
    [self keep:_saved];
}

- (void)keep:(const LookLink::Look&)look {
    SavedLook::write(*look);
    _looks->save(look);
}

- (BOOL)hasChosen {
    return _looks->own() != nullptr;
}

- (void)startAs:(NSString*)person {
    [self keep:std::make_shared<const AvatarLook>(Wardrobe::with_person({}, person.UTF8String))];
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
