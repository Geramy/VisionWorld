import Foundation

/// Fixed header emitted by the private microphone. Reject files that do not match it.
enum LemonPrivateWave {
    static func samples(_ recording: Data) throws -> Data {
        guard recording.count > 44, recording.count <= 48_000 * 2 * 60 + 44 else {
            throw CocoaError(.fileReadCorruptFile)
        }
        let header = Array(recording.prefix(44))
        func word(_ offset: Int) -> UInt32 {
            UInt32(header[offset]) | UInt32(header[offset + 1]) << 8
                | UInt32(header[offset + 2]) << 16 | UInt32(header[offset + 3]) << 24
        }
        guard word(0) == 0x46464952, word(4) == recording.count - 8, word(8) == 0x45564157,
              word(12) == 0x20746d66, word(16) == 16, word(20) == 0x00010001,
              word(24) == 48_000, word(28) == 96_000, word(32) == 0x00100002,
              word(36) == 0x61746164, word(40) == recording.count - 44,
              (recording.count - 44).isMultiple(of: 2) else {
            throw CocoaError(.fileReadCorruptFile)
        }
        return Data(recording.dropFirst(44))
    }
}
