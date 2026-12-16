#if VW_DEVELOPMENT
import Foundation

@main @MainActor
enum LemonDevelopmentTraceTest {
    static func main() throws {
        let folder = FileManager.default.temporaryDirectory.appending(path: UUID().uuidString)
        defer { try? FileManager.default.removeItem(at: folder) }
        let url = folder.appending(path: "latest.json")
        let trace = LemonDevelopmentTrace(scope: "not-for-disk", url: url)
        for next in 0..<12 {
            let start = ContinuousClock.now
            trace.begin("Question \(next) https://device.example/api", at: start)
            trace.timing(.transcription, from: start, to: start + .milliseconds(13))
            trace.timing(.reasoning, from: start, to: start + .milliseconds(21))
            trace.timing(.playback, from: start, to: start + .milliseconds(35))
            trace.decision(["world_surroundings"])
            trace.finish("played", response: "A bench. Password is example.")
        }
        precondition(trace.turns.count == 8 && trace.turns.first?.question.hasPrefix("Question 4") == true)
        precondition(trace.turns.first?.transcriptionMs == 13 && trace.turns.first?.reasoningMs == 21)
        precondition(trace.turns.first?.voiceGenerationMs == nil && trace.turns.first?.playbackMs == 35)
        let file = try String(contentsOf: url, encoding: .utf8)
        precondition(file.contains("world_surroundings") && file.contains("milliseconds"))
        precondition(!file.contains("device.example") && !file.contains("is example") && !file.contains("not-for-disk"))
        trace.clear()
        precondition(trace.turns.isEmpty && !FileManager.default.fileExists(atPath: url.path))
        let guest = LemonDevelopmentTrace(scope: "guest")
        guest.begin("Question")
        guest.finish("cancelled")
        precondition(guest.turns.last?.outcome == "cancelled" && !FileManager.default.fileExists(atPath: url.path))
    }
}
#endif
