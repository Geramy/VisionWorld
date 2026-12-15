import Foundation

/// Serialize the SDK calls away from the UI. Persist a node, never a temporary loopback port.
actor LemonNetwork {
    static let shared = LemonNetwork()

    func invite() -> String? {
        guard let code = VWLemonMesh.invitation(), code.count == 8,
              code.allSatisfy({ $0.isASCII && $0.isNumber }) else { return nil }
        return code
    }

    func machines() -> [LemonMachine]? {
        VWLemonMesh.machines()?.compactMap { node, name in
            guard !node.isEmpty, !node.contains("/"), node != ".", node != ".." else { return nil }
            let id = URL(string: "nexus://peer")!.appending(component: node)
            return LemonMachine(name: name, id: id)
        }.sorted { $0.name < $1.name }
    }

    func resolve(_ url: URL) throws -> URL {
        guard url.scheme == "nexus" else { return url }
        let path = url.pathComponents
        guard path.count >= 4, url.host == "peer", path[2] == "v1" else { throw URLError(.badURL) }
        let port = VWLemonMesh.port(for: path[1])
        guard port > 0, let local = URL(string: "http://127.0.0.1:\(port)") else {
            throw URLError(.cannotConnectToHost)
        }
        return local.appending(path: path.dropFirst(2).joined(separator: "/"))
    }
}
