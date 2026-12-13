import CryptoKit
import Foundation

// See CryptoKitDoor.h.


private func data(_ bytes: UnsafePointer<UInt8>?, _ length: Int) -> Data {
    guard let bytes, length > 0 else { return Data() }
    return Data(bytes: bytes, count: length)
}

private func put(_ bytes: some Sequence<UInt8>, _ out: UnsafeMutablePointer<UInt8>) {
    for (i, byte) in bytes.enumerated() { out[i] = byte }
}

@_cdecl("vw_crypto_make_keys")
public func vwCryptoMakeKeys(_ secret: UnsafeMutablePointer<UInt8>, _ open: UnsafeMutablePointer<UInt8>) {
    let key = Curve25519.KeyAgreement.PrivateKey()
    put(key.rawRepresentation, secret)
    put(key.publicKey.rawRepresentation, open)
}

@_cdecl("vw_crypto_agree")
public func vwCryptoAgree(
    _ secret: UnsafePointer<UInt8>, _ open: UnsafePointer<UInt8>, _ shared: UnsafeMutablePointer<UInt8>
) -> Bool {
    guard let own = try? Curve25519.KeyAgreement.PrivateKey(rawRepresentation: data(secret, 32)),
        let other = try? Curve25519.KeyAgreement.PublicKey(rawRepresentation: data(open, 32)),
        let agreed = try? own.sharedSecretFromKeyAgreement(with: other)
    else { return false }
    agreed.withUnsafeBytes { put($0, shared) }
    return true
}

@_cdecl("vw_crypto_sha256")
public func vwCryptoSHA256(_ bytes: UnsafePointer<UInt8>?, _ length: Int, _ hash: UnsafeMutablePointer<UInt8>) {
    put(SHA256.hash(data: data(bytes, length)), hash)
}

@_cdecl("vw_crypto_hmac")
public func vwCryptoHMAC(
    _ key: UnsafePointer<UInt8>?, _ keyLength: Int, _ bytes: UnsafePointer<UInt8>?, _ length: Int,
    _ code: UnsafeMutablePointer<UInt8>
) {
    put(HMAC<SHA256>.authenticationCode(for: data(bytes, length), using: SymmetricKey(data: data(key, keyLength))), code)
}

@_cdecl("vw_crypto_is_hmac")
public func vwCryptoIsHMAC(
    _ key: UnsafePointer<UInt8>?, _ keyLength: Int, _ bytes: UnsafePointer<UInt8>?, _ length: Int,
    _ code: UnsafePointer<UInt8>
) -> Bool {
    HMAC<SHA256>.isValidAuthenticationCode(
        data(code, 32), authenticating: data(bytes, length), using: SymmetricKey(data: data(key, keyLength)))
}

@_cdecl("vw_crypto_seal")
public func vwCryptoSeal(
    _ key: UnsafePointer<UInt8>, _ nonce: UnsafePointer<UInt8>, _ also: UnsafePointer<UInt8>?, _ alsoLength: Int,
    _ text: UnsafePointer<UInt8>?, _ length: Int, _ sealed: UnsafeMutablePointer<UInt8>
) -> Bool {
    guard let number = try? ChaChaPoly.Nonce(data: data(nonce, 12)),
        let box = try? ChaChaPoly.seal(
            data(text, length), using: SymmetricKey(data: data(key, 32)), nonce: number,
            authenticating: data(also, alsoLength))
    else { return false }
    put(box.ciphertext, sealed)
    put(box.tag, sealed + length)
    return true
}

@_cdecl("vw_crypto_open")
public func vwCryptoOpen(
    _ key: UnsafePointer<UInt8>, _ nonce: UnsafePointer<UInt8>, _ also: UnsafePointer<UInt8>?, _ alsoLength: Int,
    _ sealed: UnsafePointer<UInt8>, _ length: Int, _ text: UnsafeMutablePointer<UInt8>
) -> Bool {
    guard length >= 16, let number = try? ChaChaPoly.Nonce(data: data(nonce, 12)),
        let box = try? ChaChaPoly.SealedBox(
            nonce: number, ciphertext: data(sealed, length - 16), tag: data(sealed + length - 16, 16)),
        let opened = try? ChaChaPoly.open(
            box, using: SymmetricKey(data: data(key, 32)), authenticating: data(also, alsoLength))
    else { return false }
    put(opened, text)
    return true
}
