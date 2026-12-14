import AVFAudio

/// Wait for the system voice to finish before opening the microphone for another question.
@MainActor
final class LemonVoice: NSObject, @preconcurrency AVSpeechSynthesizerDelegate {
    private let reader = AVSpeechSynthesizer()
    private var reading: AVSpeechUtterance?
    private var started = false
    private var completion: CheckedContinuation<Void, Error>?
    private var startTimeout: Task<Void, Never>?

    override init() {
        super.init()
        reader.delegate = self
    }

    func speak(_ words: String) async throws {
        try Task.checkCancellation()
        let utterance = AVSpeechUtterance(string: words)
        try await withCheckedThrowingContinuation { continuation in
            completion = continuation
            reading = utterance
            started = false
            reader.speak(utterance)
            startTimeout = Task {
                try? await Task.sleep(for: .seconds(10))
                guard !Task.isCancelled, reading === utterance, !started else { return }
                stop()
            }
        }
    }

    func stop() {
        finish(CancellationError())
        reader.stopSpeaking(at: .immediate)
    }

    func speechSynthesizer(_ synthesizer: AVSpeechSynthesizer, didStart utterance: AVSpeechUtterance) {
        if reading === utterance { started = true }
    }

    func speechSynthesizer(_ synthesizer: AVSpeechSynthesizer, didFinish utterance: AVSpeechUtterance) {
        if reading === utterance { finish(nil) }
    }

    func speechSynthesizer(_ synthesizer: AVSpeechSynthesizer, didCancel utterance: AVSpeechUtterance) {
        if reading === utterance { finish(CancellationError()) }
    }

    private func finish(_ error: Error?) {
        startTimeout?.cancel()
        startTimeout = nil
        reading = nil
        if let error { completion?.resume(throwing: error) }
        else { completion?.resume() }
        completion = nil
    }
}
