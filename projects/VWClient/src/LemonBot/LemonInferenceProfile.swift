import Foundation

enum LemonInferenceProfile: Equatable {
    case world, conversation, imagination

    enum Capability: String {
        case unknown, lemonLlama, greedyLoom

        static func catalog(model: String, owner: String?, recipe: String?, checkpoint: String? = nil) -> Self {
            guard owner == "lemonade" else { return .unknown }
            if recipe == "loom", model == "Qwen4-35B-A3B-Loom",
               checkpoint == "loom-fun/Qwen-Qwen4-35B-A3B-loom" { return .greedyLoom }
            guard recipe == "llamacpp",
                  ["Bonsai-8B-gguf", "Gemma-4-E4B-it-GGUF"].contains(model) else { return .unknown }
            return .lemonLlama
        }
    }

    #if VW_DEVELOPMENT
    static func developmentCapability(server: URL, model: String, arguments: [String: Any]) -> Capability? {
        guard let endpoint = arguments["LemonDevelopmentLoomEndpoint"] as? String,
              let expectedModel = arguments["LemonDevelopmentLoomModel"] as? String,
              model == "loom-fun/Qwen-Qwen4-35B-A3B-loom", expectedModel == model,
              endpoint == server.absoluteString else { return nil }
        return .greedyLoom
    }
    #endif

    static func idleForWarmup(_ data: Data) -> Bool {
        struct Health: Decodable {
            let status: String
            let version: String
            let all_models_loaded: [Loaded]
            struct Loaded: Decodable { let model_name: String }
        }
        guard let health = try? JSONDecoder().decode(Health.self, from: data),
              health.status == "ok", !health.version.isEmpty else { return false }
        return health.all_models_loaded.isEmpty
    }

    func apply(to body: inout [String: Any], capability: Capability) {
        guard capability != .unknown else { return }
        let temperature: Double, topP: Double, tokens: Int
        switch self {
        case .world: (temperature, topP, tokens) = (0.2, 0.8, 128)
        case .conversation: (temperature, topP, tokens) = (0.7, 0.8, 192)
        case .imagination: (temperature, topP, tokens) = (0.9, 0.95, 512)
        }
        if capability == .lemonLlama {
            body["temperature"] = temperature
            body["top_p"] = topP
        }
        body["max_tokens"] = tokens
        body["chat_template_kwargs"] = self == .imagination && capability != .greedyLoom ? nil : ["enable_thinking": false]
    }
    func encodedRequest(model: String, messages: [[String: Any]], offerTools: Bool,
                        capability: Capability) throws -> Data {
        var body: [String: Any] = ["model": model, "messages": messages, "stream": false]
        if offerTools {
            body["tools"] = LemonWorldTool.definitions
            body["tool_choice"] = "auto"
        }
        apply(to: &body, capability: capability)
        return try JSONSerialization.data(withJSONObject: body)
    }
}
