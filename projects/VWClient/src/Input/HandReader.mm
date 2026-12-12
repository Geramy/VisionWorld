#include <VWClient/Input/HandReader.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {

HandReader::HandReader()
    : tracker_([NSUserDefaults.standardUserDefaults boolForKey:@"WalkWithRightHand"]
                   ? Hand::Right
                   : Hand::Left) {}

}  // namespace vw::client
