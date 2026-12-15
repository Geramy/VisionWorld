import Foundation

enum VWLemonExpression { case idle, listening, waiting, speaking, opening }

// Exercise the production turn loop without opening a real microphone, account or speaker.
@MainActor final class VWWorldEngine {
    var isConnected = true
    let friends = Friends()
    let voice = Voice()
    final class Friends { var ownPerson: UInt64 = 0 }
    final class Voice {
        var ownBot: UInt64 = 8
        var expression: VWLemonExpression = .idle
        func showLemonExpression(_ value: VWLemonExpression, bot: UInt64) { expression = value }
        var privateMicReady = true
        var privateMicFailed = false
        var samples: Data?
        var listens = 0
        var acknowledgements = 0
        func acknowledgePrivateSpeech() { precondition(paused); acknowledgements += 1 }
        var paused = false
        func beginPrivateTurn(_ bot: UInt64) -> Bool { listens += 1; paused = false; return bot == ownBot }
        func takeUtterance() -> Data? {
            defer { if samples != nil { paused = true }; samples = nil }
            return samples
        }
        func pausePrivateTurn() { paused = true }
        func endPrivateConversation() { paused = false }
    }
}

enum VWTestServerField { static let address: String? = nil }
@MainActor enum AVAudioApplication {
    static var allowed = true
    static func requestRecordPermission() async -> Bool { allowed }
}

@MainActor final class LemonVoice {
    static var words = [String]()
    static var shouldFinish = true
    static var stopped = false
    static var whenStarted: (() -> Void)?
    func speak(_ text: String, audio: Data? = nil, onStart: @escaping () -> Void = {}) async throws {
        Self.whenStarted?()
        onStart()
        Self.words.append(text)
        Self.stopped = false
        while !Self.shouldFinish && !Self.stopped { try await Task.sleep(for: .milliseconds(5)) }
    }
    func stop() { Self.stopped = true }
}

struct Lemonade: Equatable {
    @MainActor static var selected: Lemonade? = Lemonade(server: URL(string: "http://machine.example")!)
    let server: URL
    let voice = "af_heart"
    @MainActor static var onSpeech: (() -> Void)?
    @MainActor static var speechReply: CheckedContinuation<Data?, Never>?
    @MainActor static var delaySpeech = false
    @MainActor func speech(_ text: String) async throws -> Data? {
        Self.onSpeech?()
        if Self.delaySpeech { return await withCheckedContinuation { Self.speechReply = $0 } }
        return Data()
    }
    @MainActor static var exchanges = [[[String: String]]]()
    @MainActor static var shouldFail = false
    @MainActor static var answer: CheckedContinuation<String, Never>?
    @MainActor static var delay = false
    @MainActor static var onTranscribe: (() -> Void)?
    @MainActor func transcribe(_ wav: Data) async throws -> String {
        Self.onTranscribe?()
        return String(decoding: wav, as: UTF8.self)
    }
    @MainActor func chat(_ messages: [[String: String]]) async throws -> String {
        Self.exchanges.append(messages)
        if Self.shouldFail { throw URLError(.notConnectedToInternet) }
        if Self.delay { return await withCheckedContinuation { Self.answer = $0 } }
        return "Here."
    }
}

@main @MainActor
struct LemonConversationTest {
    static func wait(_ condition: () -> Bool) async {
        let until = ContinuousClock.now + .seconds(3)
        while !condition() && ContinuousClock.now < until { try? await Task.sleep(for: .milliseconds(5)) }
        precondition(condition())
    }

    static func main() async {
        let engine = VWWorldEngine()
        let session = LemonConversation(engine: engine, bot: 8)
        AVAudioApplication.allowed = false
        session.start(fresh: true)
        await wait { session.phase == .failed }
        precondition(engine.voice.listens == 0 && !engine.voice.paused)
        AVAudioApplication.allowed = true
        Lemonade.shouldFail = true
        engine.voice.samples = Data("Where?".utf8)
        session.start(fresh: true)
        await wait { session.phase == .failed }
        precondition(session.memory.messages.isEmpty)
        Lemonade.shouldFail = false
        var observedSpeechRequest = false
        Lemonade.onSpeech = {
            precondition(session.phase == .preparingVoice && engine.voice.paused && engine.voice.expression == .waiting)
            observedSpeechRequest = true
        }
        Lemonade.onTranscribe = {
            precondition(session.phase == .transcribing && engine.voice.paused)
            precondition(engine.voice.acknowledgements > 0)
        }
        LemonVoice.whenStarted = { precondition(session.phase == .preparingVoice && engine.voice.paused && engine.voice.expression == .waiting) }
        engine.voice.samples = Data("Where?".utf8)
        session.start(fresh: true)
        await wait { LemonVoice.words.count == 1 }
        precondition(observedSpeechRequest)
        // Audio already queued to a wireless speaker can outlast the playback callback.
        try? await Task.sleep(for: .milliseconds(120))
        precondition(engine.voice.paused && engine.voice.expression == .opening)
        await wait { session.phase == .listening }
        precondition(engine.voice.expression == .listening)
        // Quiet listening must not produce any new requests or playback.
        let exchanges = Lemonade.exchanges.count
        try? await Task.sleep(for: .milliseconds(150))
        precondition(Lemonade.exchanges.count == exchanges && LemonVoice.words.count == 1)
        engine.voice.samples = Data(" [BLANK_AUDIO]\n".utf8)
        try? await Task.sleep(for: .milliseconds(100))
        precondition(Lemonade.exchanges.count == exchanges && LemonVoice.words.count == 1)
        LemonVoice.shouldFinish = false
        engine.voice.samples = Data("What did I ask?".utf8)
        await wait { LemonVoice.words.count == 2 }
        precondition(session.phase == .speaking && engine.voice.paused && engine.voice.expression == .speaking)
        precondition(Lemonade.exchanges.last?.dropFirst().map { $0["role"] } == ["user", "assistant", "user"])
        let prompt = Lemonade.exchanges.last?.first?["content"] ?? ""
        precondition(prompt.contains("plain text without Markdown"))
        precondition(prompt.contains("Skip introductions unless asked who you are"))
        precondition(prompt.contains("suggest and imagine"))

        session.end()
        precondition(LemonVoice.stopped && session.phase == .ended && !engine.voice.paused)
        precondition(engine.voice.expression == .idle)
        Lemonade.delay = true
        engine.voice.samples = Data("Late".utf8)
        session.start(fresh: true)
        await wait { Lemonade.answer != nil }
        precondition(session.phase == .thinking)
        engine.voice.ownBot = 0
        session.checkVisit()
        Lemonade.answer?.resume(returning: "Never spoken")
        Lemonade.answer = nil
        try? await Task.sleep(for: .milliseconds(30))
        precondition(session.phase == .ended && session.memory.messages.isEmpty && LemonVoice.words.count == 2)

        engine.voice.ownBot = 8
        Lemonade.delay = false
        Lemonade.delaySpeech = true
        engine.voice.samples = Data("Discard this reply".utf8)
        session.start(fresh: true)
        await wait { Lemonade.speechReply != nil }
        precondition(session.phase == .preparingVoice)
        session.start(fresh: true)
        await wait { session.phase == .listening }
        Lemonade.speechReply?.resume(returning: Data())
        Lemonade.speechReply = nil
        try? await Task.sleep(for: .milliseconds(30))
        precondition(session.phase == .listening && session.memory.messages.isEmpty && LemonVoice.words.count == 2)
        session.end()

    }
}
