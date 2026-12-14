import AVFoundation
import Foundation
import Observation
#if canImport(Speech)
import Speech
#endif

/// On-device speech-to-text helper for the in-world Script IDE AI assistant so audio stays on the
/// headset or Mac and only text goes to the world server.
@MainActor @Observable
final class ScriptVoiceDictation {
    private(set) var isListening = false
    private(set) var transcript = ""
    private(set) var problem: String?

    #if canImport(Speech)
    @ObservationIgnored private let audioEngine = AVAudioEngine()
    @ObservationIgnored private var request: SFSpeechAudioBufferRecognitionRequest?
    @ObservationIgnored private var task: SFSpeechRecognitionTask?
    #endif

    func toggle(into onText: @escaping @MainActor (String) -> Void) {
        if isListening {
            stop()
        } else {
            start(into: onText)
        }
    }

    func start(into onText: @escaping @MainActor (String) -> Void) {
        #if canImport(Speech)
        problem = nil
        SFSpeechRecognizer.requestAuthorization { [weak self] status in
            Task { @MainActor [weak self] in
                guard let self else { return }
                guard status == .authorized else {
                    problem = "Speech recognition permission is required to talk to the AI helper."
                    return
                }
                beginCapture(into: onText)
            }
        }
        #else
        problem = "Voice dictation is not available on this platform."
        #endif
    }

    func stop() {
        #if canImport(Speech)
        if audioEngine.isRunning {
            audioEngine.stop()
            audioEngine.inputNode.removeTap(onBus: 0)
        }
        request?.endAudio()
        request = nil
        task?.cancel()
        task = nil
        #endif
        isListening = false
    }

    #if canImport(Speech)
    private func beginCapture(into onText: @escaping @MainActor (String) -> Void) {
        stop()
        guard let recognizer = SFSpeechRecognizer(), recognizer.isAvailable else {
            problem = "Speech recognizer is unavailable right now."
            return
        }
        let req = SFSpeechAudioBufferRecognitionRequest()
        req.shouldReportPartialResults = true
        if recognizer.supportsOnDeviceRecognition {
            req.requiresOnDeviceRecognition = true
        }
        request = req

        let input = audioEngine.inputNode
        let format = input.outputFormat(forBus: 0)
        input.removeTap(onBus: 0)
        input.installTap(onBus: 0, bufferSize: 1024, format: format) { buffer, _ in
            req.append(buffer)
        }
        do {
            audioEngine.prepare()
            try audioEngine.start()
            isListening = true
            task = recognizer.recognitionTask(with: req) { [weak self] result, error in
                Task { @MainActor [weak self] in
                    guard let self else { return }
                    if let result {
                        let spoken = result.bestTranscription.formattedString
                        transcript = spoken
                        onText(spoken)
                    }
                    if error != nil || (result?.isFinal ?? false) {
                        stop()
                    }
                }
            }
        } catch {
            problem = "Could not start microphone capture."
            stop()
        }
    }
    #endif
}
