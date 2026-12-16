import Foundation
enum VWLemonExpression { case idle, listening, waiting, speaking, opening, transcribing, preparingVoice }
// Exercise the production turn loop without opening a real microphone, account or speaker.
@MainActor final class VWWorldEngine {
    var isConnected = true
    var visit: UInt64 = 1
    var worldReads = 0
    var pendingWorld = false
    var snapshot = ["location": "Harbor", "players": "private test marker"]
    let friends = Friends()
    let inventory = Inventory()
    final class Inventory {
        enum Sort { case name }
        struct View { let isConnected = false, isGuest = true, isComplete = false, isInTrash = false, isSearch = false; let entries = [String]() }
        func view(after: View?, sort: Sort) -> View? { nil }
    }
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
@MainActor func VWLemonVisitNumber(_ engine: VWWorldEngine) -> UInt64 { engine.visit }
@MainActor func VWRequestLemonWorld(_ engine: VWWorldEngine, _ request: UInt64, _ land: Bool, _ search: String) -> Bool { engine.isConnected }
@MainActor func VWReadLemonWorld(_ engine: VWWorldEngine, _ request: UInt64) -> [String: String]? {
    engine.worldReads += 1
    guard !engine.pendingWorld else { return nil }
    return engine.snapshot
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
    @MainActor static var results = [[String: Any]]()
    @MainActor static var nextCalls: [LemonWorldTool.Call]?
    @MainActor static var rejectTools = false
    @MainActor static var testReply = "Here."
    @MainActor func warmIfIdle(allowed: () -> Bool) async {}
    @MainActor func worldChat(_ messages: [[String: Any]], offerTools: Bool,
                              profile: LemonInferenceProfile) async throws -> LemonWorldTool.Reply {
        if offerTools && Self.rejectTools { throw LemonadeToolSupport.unavailable }
        let facts = messages.filter { $0["role"] as? String == "tool" }
        if facts.isEmpty { Self.exchanges.append(messages.compactMap { $0 as? [String: String] }) }
        else { Self.results = facts }
        if let next = Self.nextCalls {
            Self.nextCalls = nil
            if offerTools { return .init(content: nil, calls: next) }
        }
        if Self.shouldFail { throw URLError(.notConnectedToInternet) }
        if Self.delay { return .init(content: await withCheckedContinuation { Self.answer = $0 }, calls: nil) }
        return .init(content: Self.testReply, calls: nil)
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
            precondition(session.phase == .preparingVoice && engine.voice.paused && engine.voice.expression == .preparingVoice)
            observedSpeechRequest = true
        }
        Lemonade.onTranscribe = {
            precondition(session.phase == .transcribing && engine.voice.paused && engine.voice.expression == .transcribing)
        }
        LemonVoice.whenStarted = { precondition(session.phase == .preparingVoice && engine.voice.paused && engine.voice.expression == .preparingVoice) }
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
        let listens = engine.voice.listens
        engine.voice.samples = Data(" [BLANK_AUDIO]\n".utf8)
        await wait { engine.voice.listens > listens && session.phase == .listening }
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
        precondition(session.phase == .thinking && engine.voice.expression == .waiting)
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
        Lemonade.delaySpeech = false
        LemonVoice.shouldFinish = true
        let location = LemonWorldTool.Call(id: "ask-1", type: "function",
            function: .init(name: "world_location", arguments: "{}"))
        Lemonade.nextCalls = [location]
        engine.voice.samples = Data("Where am I?".utf8)
        session.start(fresh: true)
        await wait { LemonVoice.words.count == 3 }
        precondition(LemonVoice.words.last == "Harbor" && Lemonade.results.isEmpty)
        precondition(Lemonade.exchanges.last?.last?["content"] == "Where am I?")
        precondition(session.memory.messages.count == 2)
        session.end()
        Lemonade.results = []
        Lemonade.nextCalls = [location, location]
        engine.voice.samples = Data("Where am I?".utf8)
        session.start(fresh: true)
        await wait { LemonVoice.words.count == 4 }
        precondition(Lemonade.results.isEmpty)
        session.end()
        Lemonade.rejectTools = true
        engine.voice.samples = Data("Where am I?".utf8)
        session.start(fresh: true)
        await wait { LemonVoice.words.count == 5 }
        precondition(Lemonade.results.isEmpty)
        session.end()
        Lemonade.rejectTools = false
        Lemonade.testReply = "There is a blue orb."
        let questions: [(String, [LemonWorldTool.Call]?)] = [
            ("What object am I pointing at?", nil),
            ("What is behind me?", [location]),
            ("Who owns this land?", nil)
        ]
        for (offset, test) in questions.enumerated() {
            engine.voice.samples = Data(test.0.utf8)
            Lemonade.nextCalls = test.1
            session.start(fresh: true)
            await wait { LemonVoice.words.count == 6 + offset }
            precondition(LemonVoice.words.last?.contains("enough information") == true)
            session.end()
        }
        Lemonade.testReply = "<|tool_call>call:world_look{direction: behind}"
        engine.voice.samples = Data("Tell me a joke".utf8)
        session.start(fresh: true)
        await wait { LemonVoice.words.count == 9 }
        precondition(LemonVoice.words.last?.contains("enough information") == true)
        session.end()
        Lemonade.results = []
        Lemonade.nextCalls = [location]
        engine.worldReads = 0
        engine.pendingWorld = true
        engine.voice.samples = Data("Where am I?".utf8)
        session.start(fresh: true)
        await wait { engine.worldReads > 0 }
        engine.visit = 3
        session.checkVisit()
        engine.pendingWorld = false
        try? await Task.sleep(for: .milliseconds(40))
        precondition(Lemonade.results.isEmpty && LemonVoice.words.count == 9 && session.phase == .ended)
        try! await exerciseSceneReplies(engine)
    }
}
