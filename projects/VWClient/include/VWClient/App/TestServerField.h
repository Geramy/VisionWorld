#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// What the pages need to ask for a test server, see TestServer. Main thread only.
@interface VWTestServerField : NSObject
@property(class, readonly) BOOL isOffered;

/// The server that the player enters now, if it is one for tests.
@property(class, readonly, nullable) NSString* address;

/// Who the player is there, once they entered with a name. It stays when they change their
/// name, or they would lose friends and land.
@property(class, readonly, nullable) NSString* person;

/// Whether somebody typed an address that a test server may have. The connection is not
/// encrypted, so it has to stay in a private network.
+ (BOOL)takes:(NSString*)typed NS_SWIFT_NAME(takes(_:));

/// Makes the player's name the person, unless there is one. Right before they enter, as
/// the name is whole only then.
+ (void)settlePerson;
+ (void)forgetPerson;
@end

NS_ASSUME_NONNULL_END
