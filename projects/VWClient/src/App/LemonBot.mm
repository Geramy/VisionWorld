#import <VWClient/App/Visit.hpp>

void VWRequestLemonBot(VWWorldEngine* engine, BOOL spawn) {
    [engine visit]->companion_wish->publish(spawn);
}
