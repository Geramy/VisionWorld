import AVFAudio

/// Wait for private playback to finish before opening the microphone for another question.
@MainActor
final class LemonVoice: NSObject, @preconcurrency AVSpeechSynthesizerDelegate, AVAudioPlayerDelegate {
    private let reader = AVSpeechSynthesizer()
    private var player: AVAudioPlayer?
    private var onStart: (() -> Void)?
    private var reading: AVSpeechUtterance?
    private var started = false
    private var completion: CheckedContinuation<Void, Error>?
    private var startTimeout: Task<Void, Never>?

    override init() {
        super.init()
        reader.delegate = self
    }

    func speak(_ words: String, audio: Data?, onStart: @escaping () -> Void) async throws {
        try Task.checkCancellation()
        if let audio {
            let clip = try AVAudioPlayer(data: audio)
            try await withCheckedThrowingContinuation { continuation in
                completion = continuation
                player = clip
                clip.delegate = self
                if clip.play() { onStart() }
                else { finish(CocoaError(.fileReadCorruptFile)) }
            }
            return
        }
        self.onStart = onStart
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
        player?.stop()
        finish(CancellationError())
        reader.stopSpeaking(at: .immediate)
    }

    func speechSynthesizer(_ synthesizer: AVSpeechSynthesizer, didStart utterance: AVSpeechUtterance) {
        if reading === utterance {
            started = true
            onStart?()
        }
    }

    func speechSynthesizer(_ synthesizer: AVSpeechSynthesizer, didFinish utterance: AVSpeechUtterance) {
        if reading === utterance { finish(nil) }
    }

    func speechSynthesizer(_ synthesizer: AVSpeechSynthesizer, didCancel utterance: AVSpeechUtterance) {
        if reading === utterance { finish(CancellationError()) }
    }

    func audioPlayerDidFinishPlaying(_ player: AVAudioPlayer, successfully flag: Bool) {
        if self.player === player { finish(flag ? nil : CocoaError(.fileReadCorruptFile)) }
    }

    func audioPlayerDecodeErrorDidOccur(_ player: AVAudioPlayer, error: Error?) {
        if self.player === player { finish(error ?? CocoaError(.fileReadCorruptFile)) }
    }

    private func finish(_ error: Error?) {
        startTimeout?.cancel()
        startTimeout = nil
        reading = nil
        player = nil
        onStart = nil
        if let error { completion?.resume(throwing: error) }
        else { completion?.resume() }
        completion = nil
    }
}
