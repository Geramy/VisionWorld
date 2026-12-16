#import <VWClient/App/Visit.hpp>
#import <VWClient/Friends/Friends.h>

void VWRequestLemonBot(VWWorldEngine* engine, BOOL spawn) {
    [engine visit]->companion_wish->publish(spawn);
}

uint64_t VWLemonVisitNumber(VWWorldEngine* engine) {
    const auto visit = [engine visit];
    return visit ? visit->number : 0;
}

BOOL VWRequestLemonWorld(VWWorldEngine* engine, uint64_t request, BOOL land, NSString* search) {
    const auto visit = [engine visit];
    if (!engine.isConnected || !visit || !visit->options) { return NO; }
    visit->options->link().lemon_world_requests.publish({request, land != NO, search.UTF8String});
    return YES;
}

NSDictionary<NSString*, NSString*>* VWReadLemonWorld(VWWorldEngine* engine, uint64_t request) {
    const auto visit = [engine visit];
    if (!engine.isConnected || !visit || !visit->options) { return nil; }
    const auto snapshot = visit->options->link().lemon_world.take();
    if (snapshot == nullptr || snapshot->request != request) { return nil; }
    const auto text = [](const std::string& words) { NSString* value = [NSString stringWithUTF8String:words.c_str()]; return value != nil ? value : @""; };
    bool selected_blocked = false, land_blocked = false;
    if (snapshot->selected_owner != vw::PersonId{} || snapshot->land_owner != vw::PersonId{}) {
        for (VWFriend* person in engine.friends.blocked) {
            const auto id = static_cast<vw::PersonId>(person.person);
            selected_blocked |= id == snapshot->selected_owner;
            land_blocked |= id == snapshot->land_owner;
        }
    }
    auto selected = snapshot->selected;
    if (snapshot->selected_owner != vw::PersonId{} && !snapshot->owner_name.empty()) {
        selected += selected_blocked ? " Its owner is unknown." : " Owner's in-game name: " + snapshot->owner_name;
    }
    return @{@"location": text(snapshot->location), @"surroundings": text(snapshot->surroundings),
             @"selected": text(selected), @"land": text(land_blocked ? snapshot->land_without_owner : snapshot->land),
             @"players": text(snapshot->players), @"places": text(snapshot->places),
             @"nearbyPlaces": text(snapshot->nearby_places), @"matchedPlace": text(snapshot->matched_place), @"nearestObject": text(snapshot->nearest_object)};
}
