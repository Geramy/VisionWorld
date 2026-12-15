import Foundation

@main @MainActor
enum LemonTranscriptionTest {
    static func main() async throws {
        var remote = 0
        let absent: (Data) async throws -> String = { _ in throw CocoaError(.featureUnsupported) }
        let whisper: (Data) async throws -> String = { _ in remote += 1; return "remote" }
        let local = try await LemonTranscriptionMode.onThisDevice.transcribe(Data(), local: { _ in "on this device" }, remote: whisper)
        precondition(local == "on this device" && remote == 0)
        do {
            _ = try await LemonTranscriptionMode.onThisDevice.transcribe(Data(), local: absent, remote: whisper)
            preconditionFailure("Unsupported recognition must fail without remote upload")
        } catch CocoaError.featureUnsupported {
            precondition(remote == 0)
        }
        let remoteResult = try await LemonTranscriptionMode.lemonadeWhisper.transcribe(Data(), local: absent, remote: whisper)
        precondition(remoteResult == "remote" && remote == 1)
        precondition(LemonTranscriptionMode.defaultMode == .lemonadeWhisper)
        let header: [UInt32] = [0x46464952, 38, 0x45564157, 0x20746d66, 16, 0x00010001,
                                48_000, 96_000, 0x00100002, 0x61746164, 2]
        var recording = header.withUnsafeBytes { Data($0) }
        recording.append(contentsOf: [1, 2])
        let samples = try LemonPrivateWave.samples(recording)
        precondition(samples == Data([1, 2]))
        precondition((try? LemonPrivateWave.samples(Data(recording.dropLast()))) == nil)
        recording[24] = 0
        precondition((try? LemonPrivateWave.samples(recording)) == nil)
    }
}
