#include <VWClient/Inventory/InventoryBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/App/Visit.hpp>
#include <VWClientCore/Inventory/InventoryWords.hpp>
#include <VWClientCore/Inventory/SavedPlace.hpp>
#include <VWShared/Packets/Inventory/VWInventoryLookPacket.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWShared/Text/PlainText.hpp>

#include <cstddef>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace in = vw::inventory;
using vw::client::text_from;

in::EntryId id_of(VWEntryNumber number) { return in::EntryId{number}; }

std::vector<in::EntryId> ids_of(NSArray<NSNumber*>* numbers) {
    std::vector<in::EntryId> ids;
    for (NSNumber* number in numbers) {
        ids.push_back(id_of(number.unsignedLongLongValue));
    }
    return ids;
}

/// As VWLand's Name has it, which refuses what is longer.
constexpr std::size_t kMostNameBytes = 64;

/// What is left of it once nothing odd is in it, as the server takes nothing else.
std::string name_from(NSString* typed) {
    return vw::PlainText::shortened(text_from(typed), vw::PlainText::Lines::One, kMostNameBytes);
}

vw::ByteBuffer bytes_of(NSString* text) {
    const auto words = vw::PlainText::from(text_from(text), vw::PlainText::Lines::Many);
    const auto view = std::as_bytes(std::span{words});
    return {view.begin(), view.end()};
}

}  // namespace

@interface VWInventoryOutcome ()
- (instancetype)initWithOutcome:(vw::client::InventoryOutcome)outcome;
- (const vw::ByteBuffer&)content;
@end

@implementation VWInventoryOutcome {
    vw::client::InventoryOutcome _outcome;
}

- (instancetype)initWithOutcome:(vw::client::InventoryOutcome)outcome {
    if (self = [super init]) {
        _outcome = std::move(outcome);
    }
    return self;
}

- (const vw::ByteBuffer&)content {
    return _outcome.content;
}

- (nullable NSString*)problem {
    return _outcome.is_done() ? nil
                              : vw::client::app_text(vw::client::InventoryWords::about(_outcome));
}

- (VWEntryNumber)made {
    return static_cast<VWEntryNumber>(_outcome.made);
}

- (NSString*)text {
    const auto& bytes = _outcome.content;
    return vw::client::app_text({reinterpret_cast<const char*>(bytes.data()), bytes.size()});
}

@end

@implementation VWInventory {
    std::shared_ptr<vw::client::Visit> _visit;
    std::shared_ptr<vw::client::InventoryLink> _link;
}

- (instancetype)initWithVisit:(std::shared_ptr<vw::client::Visit>)visit {
    if (self = [super init]) {
        _visit = std::move(visit);
        _link = _visit->inventory;
    }
    return self;
}

- (nullable VWInventoryView*)viewAfter:(nullable VWInventoryView*)known sort:(VWEntrySort)sort {
    auto view = _link->view();
    return [known shows:view sort:sort] ? nil
                                        : [[VWInventoryView alloc] initWithView:std::move(view)
                                                                           sort:sort];
}

- (void)openFolder:(VWEntryNumber)folder {
    _link->look_at(in::OpenFolder{id_of(folder)});
}

- (void)searchFor:(NSString*)text {
    constexpr auto kMost = vw::packets::VWInventoryLookPacket::kMaxSearchBytes;
    _link->look_at(in::SearchFor{
        vw::PlainText::shortened(text_from(text), vw::PlainText::Lines::One, kMost)});
}

- (void)lookAway {
    _link->look_at(in::LookAway{});
}

- (VWInventoryWish)wish:(in::InventoryRequest)request {
    return _link->wish(std::move(request));
}

- (VWInventoryWish)makeFolder:(NSString*)name in:(VWEntryNumber)folder {
    return [self wish:in::MakeFolder{id_of(folder), name_from(name)}];
}

- (VWInventoryWish)keepNote:(NSString*)text named:(NSString*)name in:(VWEntryNumber)folder {
    return [self
        wish:in::KeepItem{id_of(folder), in::EntryKind::Note, name_from(name), bytes_of(text)}];
}

- (VWInventoryWish)keepPlaceNamed:(NSString*)name in:(VWEntryNumber)folder {
    return [self wish:in::KeepThisPlace{id_of(folder), name_from(name)}];
}

- (VWInventoryWish)writeNote:(NSString*)text to:(VWEntryNumber)note {
    return [self wish:in::WriteItem{id_of(note), bytes_of(text)}];
}

- (VWInventoryWish)read:(VWEntryNumber)item {
    return _link->wish(id_of(item));
}

- (VWInventoryWish)rename:(VWEntryNumber)entry to:(NSString*)name {
    return [self wish:in::RenameEntry{id_of(entry), name_from(name)}];
}

- (VWInventoryWish)move:(NSArray<NSNumber*>*)entries to:(VWEntryNumber)folder {
    return [self wish:in::MoveEntries{ids_of(entries), id_of(folder)}];
}

- (VWInventoryWish)copy:(NSArray<NSNumber*>*)entries to:(VWEntryNumber)folder {
    return [self wish:in::CopyEntries{ids_of(entries), id_of(folder)}];
}

- (VWInventoryWish)letNextOwner:(VWEntryRights)rights entries:(NSArray<NSNumber*>*)entries {
    return [self wish:in::LetNextOwner{ids_of(entries), in::Rights::from_bits(
                                                            static_cast<std::uint8_t>(rights))}];
}

- (VWInventoryWish)throwAway:(NSArray<NSNumber*>*)entries {
    return [self wish:in::ThrowAway{ids_of(entries)}];
}

- (VWInventoryWish)restore:(NSArray<NSNumber*>*)entries {
    return [self wish:in::RestoreEntries{ids_of(entries)}];
}

- (VWInventoryWish)remove:(NSArray<NSNumber*>*)entries {
    return [self wish:in::RemoveEntries{ids_of(entries)}];
}

- (VWInventoryWish)emptyTrash {
    return [self wish:in::EmptyTrash{}];
}

- (VWInventoryWish)give:(NSArray<NSNumber*>*)entries toPerson:(uint64_t)person {
    return [self wish:in::GiveEntries{ids_of(entries), vw::PersonId{person}}];
}

- (VWInventoryWish)answerGift:(uint64_t)gift takesIt:(BOOL)takesIt {
    return [self wish:in::AnswerGift{in::GiftId{gift}, static_cast<bool>(takesIt)}];
}

- (nullable VWInventoryOutcome*)takeOutcome:(VWInventoryWish)wish {
    auto outcome = _link->take_outcome(wish);
    return outcome ? [[VWInventoryOutcome alloc] initWithOutcome:*std::move(outcome)] : nil;
}

- (BOOL)goToPlaceIn:(VWInventoryOutcome*)outcome {
    const auto place = vw::client::SavedPlace::in([outcome content]);
    if (place) {
        _visit->travels->travel_to(*place);
    }
    return place.has_value();
}

- (BOOL)placeThingIn:(VWInventoryOutcome*)outcome {
    const auto model = vw::packets::ModelWire::read_bytes([outcome content]);
    return model && _visit->options &&
           _visit->options->link().to_build.post(
               {.form = {.size = model->scaled_to(model->longest_made()), .model = *model}});
}

@end
