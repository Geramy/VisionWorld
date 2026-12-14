import Foundation

/// The latest exchange on this device belongs to one player in one world. A new server
/// can receive old messages only after the player goes back to their original selection.
final class LemonMemory {
    private static let prefix = "LemonBotConversation."
    private let defaults: UserDefaults
    private let key: String?
    private let server: String
    private(set) var messages: [[String: String]] = []

    init(person: UInt64, world: String, server: String, defaults: UserDefaults = .standard) {
        self.defaults = defaults
        self.server = server
        key = person == 0 ? nil : Self.prefix + "\(person)." + Data(world.utf8).base64EncodedString()
        if let key, let record = defaults.dictionary(forKey: key),
           record["server"] as? String == server {
            messages = record["messages"] as? [[String: String]] ?? []
        }
    }

    func clear() {
        messages.removeAll()
        if let key { defaults.removeObject(forKey: key) }
    }

    func append(question: String, answer: String) {
        messages += [["role": "user", "content": question], ["role": "assistant", "content": answer]]
        if let key { defaults.set(["server": server, "messages": messages] as [String: Any], forKey: key) }
    }

    static func forget(person: UInt64, world: String) {
        LemonMemory(person: person, world: world, server: "").clear()
    }
}
