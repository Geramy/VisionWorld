#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// CryptoKit has only a Swift interface. All keys, nonces and hashes are 32 bytes long.

void vw_crypto_make_keys(uint8_t* secret, uint8_t* open);
/// False when the other key is not one.
bool vw_crypto_agree(const uint8_t* secret, const uint8_t* open, uint8_t* shared);
void vw_crypto_sha256(const uint8_t* data, size_t length, uint8_t* hash);
void vw_crypto_hmac(const uint8_t* key, size_t key_length, const uint8_t* data, size_t length,
                    uint8_t* code);
bool vw_crypto_is_hmac(const uint8_t* key, size_t key_length, const uint8_t* data, size_t length,
                       const uint8_t* code);
/// `sealed` has room for 16 bytes more than the text.
bool vw_crypto_seal(const uint8_t* key, const uint8_t* nonce, const uint8_t* also, size_t also_length,
                    const uint8_t* text, size_t length, uint8_t* sealed);
/// `text` has room for 16 bytes less than `length`, which is at least 16.
bool vw_crypto_open(const uint8_t* key, const uint8_t* nonce, const uint8_t* also, size_t also_length,
                    const uint8_t* sealed, size_t length, uint8_t* text);

#ifdef __cplusplus
}
#endif
