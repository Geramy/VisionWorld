import Foundation

@main
struct LemonMemoryTest {
    static func main() {
        let suite = UUID().uuidString
        let defaults = UserDefaults(suiteName: suite)!
        defer { defaults.removePersistentDomain(forName: suite) }
        let memory = LemonMemory(person: 11, world: "one", server: "first", defaults: defaults)
        memory.append(question: "Where?", answer: "Here.")
        precondition(memory.messages.map { $0["role"] } == ["user", "assistant"])
        precondition(memory.messages.last?["content"] == "Here.")
        precondition(LemonMemory(person: 12, world: "one", server: "first", defaults: defaults).messages.isEmpty)
        precondition(LemonMemory(person: 11, world: "two", server: "first", defaults: defaults).messages.isEmpty)
        precondition(LemonMemory(person: 11, world: "one", server: "second", defaults: defaults).messages.isEmpty)
        memory.clear()
        precondition(memory.messages.isEmpty)
        let guest = LemonMemory(person: 0, world: "one", server: "first", defaults: defaults)
        guest.append(question: "Guest", answer: "Only here.")
        precondition(guest.messages.count == 2)
        precondition(LemonMemory(person: 0, world: "one", server: "first", defaults: defaults).messages.isEmpty)
    }
}
