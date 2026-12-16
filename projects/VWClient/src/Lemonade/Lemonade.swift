import Foundation

/// A turn keeps its original destination, including the Nexus node, even if Settings changes.
struct Lemonade: Equatable {
    let server: URL
    let model: String
    let voice: String
    var capability: LemonInferenceProfile.Capability = .unknown

    static func == (lhs: Self, rhs: Self) -> Bool {
        lhs.server == rhs.server && lhs.model == rhs.model && lhs.voice == rhs.voice
    }

    static var selected: Lemonade? {
        let defaults = UserDefaults.standard
        guard let address = defaults.string(forKey: "LemonMachine"),
              let server = URL(string: address),
              let model = defaults.string(forKey: "LemonChat"), !model.isEmpty else { return nil }
        let savedCapabilities = defaults.dictionary(forKey: "LemonInferenceModels")
        let capability = defaults.string(forKey: "LemonInferenceMachine") == address
            ? (savedCapabilities?[model] as? String).flatMap(LemonInferenceProfile.Capability.init(rawValue:)) ?? .unknown
            : .unknown
        #if VW_DEVELOPMENT
        let development = LemonInferenceProfile.developmentCapability(server: server, model: model,
            arguments: defaults.volatileDomain(forName: UserDefaults.argumentDomain))
        return Lemonade(server: server, model: model, voice: defaults.string(forKey: "LemonSpeechVoice") ?? "af_heart",
                        capability: development ?? capability)
        #else
        return Lemonade(server: server, model: model, voice: defaults.string(forKey: "LemonSpeechVoice") ?? "af_heart",
                        capability: capability)
        #endif
    }

    static func origin(_ address: String) -> URL? {
        guard let parts = URLComponents(string: address),
              ["http", "https"].contains(parts.scheme), let host = parts.host, !host.isEmpty,
              parts.user == nil, parts.password == nil, parts.fragment == nil,
              parts.query == nil, ["", "/"].contains(parts.path),
              (1...65535).contains(parts.port ?? 80) else { return nil }
        return parts.url
    }

    private static let session = URLSession(configuration: .ephemeral,
                                             delegate: StayOnMachine(), delegateQueue: nil)

    static func request(_ url: URL, body: Data? = nil, type: String = "application/json",
                        requestingTools: Bool = false) async throws -> Data {
        let destination = try await LemonNetwork.shared.resolve(url)
        try Task.checkCancellation()
        var request = URLRequest(url: destination, cachePolicy: .reloadIgnoringLocalCacheData)
        request.httpMethod = body == nil ? "GET" : "POST"
        request.timeoutInterval = body == nil ? 8 : 120
        request.httpBody = body
        request.setValue(type, forHTTPHeaderField: "Content-Type")
        let (data, response) = try await session.data(for: request)
        if requestingTools, let http = response as? HTTPURLResponse, [400, 422].contains(http.statusCode) {
            let error = String(decoding: data.prefix(4096), as: UTF8.self).lowercased()
            if (error.contains("tool") || error.contains("function call")) &&
                ["not support", "unsupported", "not implemented", "does not allow"].contains(where: error.contains) {
                throw LemonadeToolSupport.unavailable
            }
        }
        guard let http = response as? HTTPURLResponse, (200...299).contains(http.statusCode)
        else { throw URLError(.badServerResponse) }
        return data
    }

    private struct Model: Decodable {
        let id: String
        let labels: [String]?
        let downloaded: Bool?
        let owned_by: String?
        let recipe: String?
        let checkpoint: String?
    }
    private struct Catalog: Decodable { let data: [Model] }

    static func chatModels(_ data: Data) throws -> [String] {
        let catalog = try JSONDecoder().decode(Catalog.self, from: data)
        return catalog.data.filter {
            $0.labels?.contains("chat") == true && $0.downloaded != false && !$0.id.isEmpty
        }.map(\.id).sorted()
    }

    static func inferenceModels(_ data: Data) throws -> [String: String] {
        var profiles: [String: String] = [:]
        for item in try JSONDecoder().decode(Catalog.self, from: data).data
            where item.downloaded == true && item.labels?.contains("chat") == true {
            let capability = LemonInferenceProfile.Capability.catalog(model: item.id, owner: item.owned_by,
                recipe: item.recipe, checkpoint: item.checkpoint)
            if capability != .unknown { profiles[item.id] = capability.rawValue }
        }
        return profiles
    }

    @MainActor func warmIfIdle(allowed: () -> Bool) async {
        await warmIfIdle(allowed: allowed) { url, body in
            try await Self.request(url, body: body)
        }
    }

    @MainActor func warmIfIdle(allowed: () -> Bool, send: (URL, Data?) async throws -> Data) async {
        guard capability != .unknown, allowed(), !Task.isCancelled,
              let catalog = try? await send(server.appending(path: "v1/models"), nil),
              let profiles = try? Self.inferenceModels(catalog), profiles[model] == capability.rawValue,
              allowed(), !Task.isCancelled,
              let health = try? await send(server.appending(path: "v1/health"), nil),
              LemonInferenceProfile.idleForWarmup(health), allowed(), !Task.isCancelled,
              let body = try? JSONSerialization.data(withJSONObject: ["model_name": model]) else { return }
        _ = try? await send(server.appending(path: "v1/load"), body)
    }

    static func supportsKokoro(_ data: Data) throws -> Bool {
        try JSONDecoder().decode(Catalog.self, from: data).data.contains {
            $0.id == "kokoro-v1" && $0.downloaded != false
        }
    }

    func speech(_ text: String) async throws -> Data? {
        guard voice != "system" else { return nil }
        let body = try JSONSerialization.data(withJSONObject: [
            "model": "kokoro-v1", "voice": voice, "input": text,
            "response_format": "wav", "stream": false
        ])
        return try await Self.request(server.appending(path: "v1/audio/speech"), body: body)
    }

    func transcribe(_ wav: Data) async throws -> String {
        let boundary = UUID().uuidString
        var body = Data("--\(boundary)\r\nContent-Disposition: form-data; name=\"model\"\r\n\r\nWhisper-Base\r\n".utf8)
        body.append(Data("--\(boundary)\r\nContent-Disposition: form-data; name=\"file\"; filename=\"voice.wav\"\r\nContent-Type: audio/wav\r\n\r\n".utf8))
        body.append(wav)
        body.append(Data("\r\n--\(boundary)--\r\n".utf8))
        let data = try await Self.request(server.appending(path: "v1/audio/transcriptions"),
                                          body: body, type: "multipart/form-data; boundary=\(boundary)")
        struct Transcript: Decodable { let text: String }
        return try JSONDecoder().decode(Transcript.self, from: data).text
    }

    func worldChat(_ messages: [[String: Any]], offerTools: Bool, profile: LemonInferenceProfile) async throws -> LemonWorldTool.Reply {
        let body = try profile.encodedRequest(model: model, messages: messages, offerTools: offerTools,
                                              capability: capability)
        let data = try await Self.request(server.appending(path: "v1/chat/completions"), body: body, requestingTools: offerTools)
        struct Choice: Decodable { let message: LemonWorldTool.Reply }
        struct Answer: Decodable { let choices: [Choice] }
        guard let reply = try JSONDecoder().decode(Answer.self, from: data).choices.first
        else { throw URLError(.cannotParseResponse) }
        return reply.message
    }
}

private final class StayOnMachine: NSObject, URLSessionTaskDelegate {
    func urlSession(_ session: URLSession, task: URLSessionTask,
                    willPerformHTTPRedirection response: HTTPURLResponse, newRequest request: URLRequest,
                    completionHandler: @escaping (URLRequest?) -> Void) {
        completionHandler(nil)
    }
}
