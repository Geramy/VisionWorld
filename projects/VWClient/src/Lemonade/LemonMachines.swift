import Foundation

struct LemonMachine: Identifiable, Equatable {
    let name: String
    let id: URL
    static func beacon(_ data: Data, from host: String) -> Self? {
        guard let fields = try? JSONDecoder().decode([String: String].self, from: data),
              fields["service"] == "lemonade", let name = fields["hostname"], !name.isEmpty,
              let address = fields["url"], var parts = URLComponents(string: address),
              parts.host == host, parts.path == "/api/v1/" else { return nil }
        parts.path = ""
        guard let origin = Lemonade.origin(parts.string ?? "") else { return nil }
        return Self(name: name, id: origin)
    }

    /// Listen only while the picker is visible. A beacon can suggest a host, never select it.
    static func nearby() async throws -> [Self] {
        guard let listener = VWLemonBeacons(port: 13305) else { throw URLError(.cannotConnectToHost) }
        var found = [URL: Self]()
        for _ in 0..<24 {
            try await Task.sleep(for: .milliseconds(250))
            listener.receive { host, data in
                if let machine = beacon(data, from: host) { found[machine.id] = machine }
            }
        }
        return found.values.sorted { $0.name < $1.name }
    }
}
