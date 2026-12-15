#if VW_DEVELOPMENT
import Foundation

/// A private development artifact. Neither the trace nor its scope is sent to any server.
@MainActor
final class LemonDevelopmentTrace {
    @TaskLocal static var active: LemonDevelopmentTrace?

    struct Entry: Codable {
        var question: String
        var tools: [String] = []
        var outcome = "pending"
        var response: String?
        var milliseconds = 0
        var transcriptionMs: Int?
        var reasoningMs: Int?
        var voiceGenerationMs: Int?
        var playbackMs: Int?
    }

    private struct File: Codable { let turns: [Entry] }
    private static var current: LemonDevelopmentTrace?
    private let scope: String
    private let url: URL?
    private(set) var turns: [Entry] = []
    private var started = ContinuousClock.now
    private var retired = false

    static var directory: URL? {
        FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask).first?
            .appending(path: "LemonBotDevelopment", directoryHint: .isDirectory)
    }

    static func select(person: UInt64, world: String, machine: String, visit: UInt64) -> LemonDevelopmentTrace {
        let scope = "\(person)\u{0}\(world)\u{0}\(machine)\u{0}\(visit)"
        let url = directory?.appending(path: "latest.json")
        if let current, current.scope == scope { return current }
        current?.retire()
        if let url { try? FileManager.default.removeItem(at: url) }
        let trace = LemonDevelopmentTrace(scope: scope, url: person == 0 ? nil : url)
        current = trace
        return trace
    }

    init(scope: String, url: URL? = nil) {
        self.scope = scope
        self.url = url
    }

    static func clearIfScopeChanged(person: UInt64, world: String, machine: String, visit: UInt64) {
        guard let current,
              current.scope != "\(person)\u{0}\(world)\u{0}\(machine)\u{0}\(visit)" else { return }
        current.retire()
        self.current = nil
    }

    enum Phase { case transcription, reasoning, voiceGeneration, playback }

    func begin(_ question: String, at capture: ContinuousClock.Instant = .now) {
        started = capture
        turns.append(Entry(question: Self.bounded(question)))
        if turns.count > 8 { turns.removeFirst(turns.count - 8) }
        save()
    }

    func decision(_ validatedLabels: [String]) {
        guard !turns.isEmpty, turns[turns.count - 1].outcome == "pending" else { return }
        turns[turns.count - 1].tools = Array(validatedLabels.prefix(4))
        save()
    }

    func timing(_ phase: Phase, from start: ContinuousClock.Instant, to end: ContinuousClock.Instant = .now) {
        guard !turns.isEmpty, turns[turns.count - 1].outcome == "pending" else { return }
        let elapsed = Self.milliseconds(from: start, to: end)
        switch phase {
        case .transcription: turns[turns.count - 1].transcriptionMs = elapsed
        case .reasoning: turns[turns.count - 1].reasoningMs = elapsed
        case .voiceGeneration: turns[turns.count - 1].voiceGenerationMs = elapsed
        case .playback: turns[turns.count - 1].playbackMs = elapsed
        }
        save()
    }

    private static func milliseconds(from start: ContinuousClock.Instant, to end: ContinuousClock.Instant) -> Int {
        let elapsed = start.duration(to: end).components
        return Int(elapsed.seconds * 1000 + elapsed.attoseconds / 1_000_000_000_000_000)
    }

    func finish(_ outcome: String, response: String? = nil) {
        guard !turns.isEmpty, turns[turns.count - 1].outcome == "pending" else { return }
        turns[turns.count - 1].outcome = outcome
        turns[turns.count - 1].response = response.map(Self.bounded)
        turns[turns.count - 1].milliseconds = Self.milliseconds(from: started, to: .now)
        save()
    }

    func clear() {
        turns = []
        if let url { try? FileManager.default.removeItem(at: url) }
    }

    private func retire() {
        clear()
        retired = true
    }

    private static func bounded(_ text: String) -> String {
        // Never retain URLs or obvious credential fields spoken/read aloud.
        let sensitive = #"(?:\b[a-z][a-z0-9+.-]*://\S+|\b(?:password|token|api[ -]?key|secret|credential)\b.*)"#
        let clean = text.replacingOccurrences(of: sensitive, with: "[redacted]", options: [.regularExpression, .caseInsensitive])
        return String(clean.prefix(600))
    }

    private func save() {
        guard !retired, let url else { return }
        let record = File(turns: turns)
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.prettyPrinted, .sortedKeys]
        do {
            try FileManager.default.createDirectory(at: url.deletingLastPathComponent(), withIntermediateDirectories: true,
                                                    attributes: [.posixPermissions: 0o700])
            let data = try encoder.encode(record)
            try data.write(to: url, options: .atomic)
            try FileManager.default.setAttributes([.posixPermissions: 0o600], ofItemAtPath: url.path)
            var local = url
            var values = URLResourceValues()
            values.isExcludedFromBackup = true
            try local.setResourceValues(values)
        } catch {
            // This optional development trace never interrupts conversation.
        }
    }
}
#endif
