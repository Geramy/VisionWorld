import Foundation
#if os(visionOS)
import AVFoundation
import Speech
#endif

@MainActor
final class LemonDeviceTranscription {
    enum Problem: LocalizedError {
        case permission, unavailable, recording, timedOut

        var errorDescription: String? {
            switch self {
            case .permission:
                return String(localized: "Allow speech recognition in system settings to transcribe on this device.")
            case .unavailable:
                return String(localized: "On-device speech recognition isn’t available for your language. You can choose Lemonade Whisper in Artificial Intelligence settings to send audio there instead.")
            case .recording:
                return String(localized: "I couldn’t read that recording. Please try again.")
            case .timedOut:
                return String(localized: "On-device speech recognition took too long. Please try again.")
            }
        }
    }

    #if os(visionOS)
    private var task: SFSpeechRecognitionTask?
    private var completion: CheckedContinuation<String, Error>?
    private var timeout: Task<Void, Never>?
    private var generation = 0

    private func recognizer() throws -> SFSpeechRecognizer {
        let locale = Locale.preferredLanguages.first.map(Locale.init(identifier:)) ?? .current
        let available = SFSpeechRecognizer.supportedLocales()
        let language = locale.language.languageCode
        let candidates = [locale] + available.filter { $0.language.languageCode == language }
            .sorted { $0.identifier < $1.identifier }
        for candidate in candidates {
            if let recognizer = SFSpeechRecognizer(locale: candidate),
               recognizer.supportsOnDeviceRecognition, recognizer.isAvailable {
                return recognizer
            }
        }
        throw Problem.unavailable
    }

    func prepare() async throws {
        let status = await withCheckedContinuation { continuation in
            SFSpeechRecognizer.requestAuthorization { continuation.resume(returning: $0) }
        }
        try Task.checkCancellation()
        guard status == .authorized else { throw Problem.permission }
        _ = try recognizer()
    }

    func transcribe(_ recording: Data) async throws -> String {
        try Task.checkCancellation()
        guard SFSpeechRecognizer.authorizationStatus() == .authorized else { throw Problem.permission }
        let recognizer = try recognizer()
        let buffer = try Self.buffer(recording)
        stop()
        let id = generation
        return try await withTaskCancellationHandler {
            try await withCheckedThrowingContinuation { continuation in
                completion = continuation
                let request = SFSpeechAudioBufferRecognitionRequest()
                request.requiresOnDeviceRecognition = true
                request.shouldReportPartialResults = false
                task = recognizer.recognitionTask(with: request) { [weak self] result, error in
                    let text = result?.isFinal == true ? result?.bestTranscription.formattedString : nil
                    let failed = error != nil
                    Task { @MainActor in
                        guard let self, self.generation == id else { return }
                        if let text { self.finish(.success(text)) }
                        else if failed { self.finish(.failure(Problem.unavailable)) }
                    }
                }
                request.append(buffer)
                request.endAudio()
                timeout = Task { [weak self] in
                    do { try await Task.sleep(for: .seconds(12)) } catch { return }
                    guard let self, self.generation == id else { return }
                    finish(.failure(Problem.timedOut))
                }
            }
        } onCancel: {
            Task { @MainActor [weak self] in
                guard let self, self.generation == id else { return }
                stop()
            }
        }
    }

    func stop() { finish(.failure(CancellationError())) }

    private func finish(_ result: Result<String, Error>) {
        generation += 1
        let pending = completion
        completion = nil
        timeout?.cancel()
        timeout = nil
        task?.cancel()
        task = nil
        pending?.resume(with: result)
    }

    private static func buffer(_ wave: Data) throws -> AVAudioPCMBuffer {
        let pcm = try LemonPrivateWave.samples(wave)
        guard let format = AVAudioFormat(commonFormat: .pcmFormatInt16, sampleRate: 48_000, channels: 1,
                                         interleaved: false),
              let buffer = AVAudioPCMBuffer(pcmFormat: format, frameCapacity: AVAudioFrameCount(pcm.count / 2)),
              let samples = buffer.int16ChannelData?[0] else { throw Problem.recording }
        pcm.copyBytes(to: UnsafeMutableRawBufferPointer(start: samples, count: pcm.count))
        buffer.frameLength = buffer.frameCapacity
        return buffer
    }
    #else
    func prepare() async throws { throw Problem.unavailable }
    func transcribe(_ recording: Data) async throws -> String { throw Problem.unavailable }
    func stop() {}
    #endif
}
