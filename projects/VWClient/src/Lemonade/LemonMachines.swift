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
        let fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)
        guard fd >= 0 else { throw URLError(.cannotConnectToHost) }
        defer { close(fd) }
        var reuse: Int32 = 1
        setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &reuse, socklen_t(MemoryLayout.size(ofValue: reuse)))
        var address = sockaddr_in()
        address.sin_len = UInt8(MemoryLayout<sockaddr_in>.size)
        address.sin_family = sa_family_t(AF_INET)
        address.sin_port = UInt16(13305).bigEndian
        let result = withUnsafePointer(to: &address) { pointer in
            pointer.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                bind(fd, $0, socklen_t(MemoryLayout<sockaddr_in>.size))
            }
        }
        guard result == 0 else { throw URLError(.cannotConnectToHost) }
        var found = [URL: Self]()
        var bytes = [UInt8](repeating: 0, count: 2048)
        for _ in 0..<24 {
            try await Task.sleep(for: .milliseconds(250))
            for _ in 0..<32 {
                var sender = sockaddr_in()
                var size = socklen_t(MemoryLayout<sockaddr_in>.size)
                let count = withUnsafeMutablePointer(to: &sender) { pointer in
                    pointer.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                        recvfrom(fd, &bytes, 2048, MSG_DONTWAIT, $0, &size)
                    }
                }
                guard count > 0 else { break }
                var host = [CChar](repeating: 0, count: Int(INET_ADDRSTRLEN))
                guard inet_ntop(AF_INET, &sender.sin_addr, &host, socklen_t(host.count)) != nil,
                      let machine = beacon(Data(bytes.prefix(count)), from: String(cString: host)) else { continue }
                found[machine.id] = machine
            }
        }
        return found.values.sorted { $0.name < $1.name }
    }
}
