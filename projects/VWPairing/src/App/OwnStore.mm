#include "OwnStore.hpp"

#import <Foundation/Foundation.h>

namespace vw::pairing {

const SystemCrypto& system_crypto() {
    static const SystemCrypto kCrypto;
    return kCrypto;
}

PairKeychain own_store() {
    // The settings go with the app, the keychain does not.
    NSString* const been_here = @"MayKeepPairs";
    if (![NSUserDefaults.standardUserDefaults boolForKey:been_here]) {
        PairKeychain::remove_all();
        [NSUserDefaults.standardUserDefaults setBool:YES forKey:been_here];
    }
    return {};
}

}  // namespace vw::pairing
