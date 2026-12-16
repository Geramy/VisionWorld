import Foundation

@main
enum LemonInferenceProfileTest {
    static func main() throws {
        for (question, expected) in [
            ("Where am I?", LemonInferenceProfile.world), ("How many players are nearby?", .world),
            ("Find Lantern Shore", .world), ("How are you?", .conversation),
            ("Make up a town nearby for my story", .imagination), ("Suggest a name for a village", .imagination)
        ] {
            precondition(LemonTurnIntent.classify([["role": "user", "content": question]]).profile == expected, question)
        }
        let naming = [["role": "user", "content": "Invent a name for a floating town"],
                      ["role": "assistant", "content": "“Silver Pier” or “Moon Harbor”"]]
        func follow(_ words: String) -> LemonWorldReference? {
            LemonWorldReference.resolve(naming + [["role": "user", "content": words]])
        }
        precondition(follow("What name did you invent?") == .nameRecall("“Silver Pier” or “Moon Harbor”"))
        precondition(follow("Is it real?") == .reality(nil))
        precondition(follow("How would I get there?") == .fictionalRoute(nil))
        precondition(LemonWorldReference.resolve([
            ["role": "user", "content": "Invent a name for my cat"], ["role": "assistant", "content": "Petal"],
            ["role": "user", "content": "Is it real?"]]) == nil)
        let loomModel = "Qwen4-35B-A3B-Loom"
        let loomCheckpoint = "loom-fun/Qwen-Qwen4-35B-A3B-loom"
        precondition(LemonInferenceProfile.Capability.catalog(model: loomModel, owner: "lemonade",
            recipe: "loom", checkpoint: loomCheckpoint) == .greedyLoom)
        precondition(LemonInferenceProfile.Capability.catalog(model: loomModel, owner: "lemonade",
            recipe: "loom") == .unknown)
        precondition(LemonInferenceProfile.idleForWarmup(Data(#"{"status":"ok","version":"1","all_models_loaded":[]}"#.utf8)))
        precondition(!LemonInferenceProfile.idleForWarmup(Data(#"{"status":"ok","version":"1","all_models_loaded":[{"model_name":"other"}]}"#.utf8)))
        precondition(!LemonInferenceProfile.idleForWarmup(Data(#"{"status":"ok","version":"1"}"#.utf8)))
        var payload = ["model": "example", "stream": false] as [String: Any]
        precondition(LemonInferenceProfile.Capability.catalog(model: "Bonsai-8B-gguf", owner: nil, recipe: nil) == .unknown)
        precondition(LemonInferenceProfile.Capability.catalog(model: "Bonsai-8B-gguf", owner: "lemonade", recipe: "llamacpp") == .lemonLlama)
        precondition(LemonInferenceProfile.Capability.catalog(model: "Qwen4-35B-A3B", owner: "lemonade", recipe: "llamacpp") == .unknown)
        LemonInferenceProfile.world.apply(to: &payload, capability: .unknown)
        precondition(Set(payload.keys) == ["model", "stream"])
        for (profile, temperature, topP, tokens) in [
            (LemonInferenceProfile.world, 0.2, 0.8, 128),
            (.conversation, 0.7, 0.8, 192), (.imagination, 0.9, 0.95, 512)
        ] {
            var body: [String: Any] = [:]
            profile.apply(to: &body, capability: .lemonLlama)
            precondition(body["temperature"] as? Double == temperature)
            precondition(body["top_p"] as? Double == topP)
            precondition(body["max_tokens"] as? Int == tokens)
            precondition((body["chat_template_kwargs"] as? [String: Bool])?["enable_thinking"] == (profile == .imagination ? nil : false))
            precondition(body["top_k"] == nil)
        }
        let messages = [["role": "user", "content": "Where am I?"]]
        let encoded = try LemonInferenceProfile.world.encodedRequest(
            model: "Bonsai-8B-gguf", messages: messages, offerTools: true, capability: .lemonLlama)
        let world = try JSONSerialization.jsonObject(with: encoded) as? [String: Any]
        precondition(world?["model"] as? String == "Bonsai-8B-gguf")
        precondition(world?["messages"] as? [[String: String]] == messages)
        precondition(world?["tool_choice"] as? String == "auto" && world?["tools"] != nil)
        let greedy = try LemonInferenceProfile.conversation.encodedRequest(
            model: "loom-fun/Qwen-Qwen4-35B-A3B-loom", messages: messages, offerTools: false, capability: .greedyLoom)
        let loom = try JSONSerialization.jsonObject(with: greedy) as? [String: Any]
        precondition(loom?["max_tokens"] as? Int == 192 && loom?["chat_template_kwargs"] != nil)
        precondition(loom?["temperature"] == nil && loom?["top_p"] == nil && loom?["top_k"] == nil && loom?["tools"] == nil)
        let generic = try LemonInferenceProfile.imagination.encodedRequest(
            model: "unknown", messages: messages, offerTools: false, capability: .unknown)
        let untouched = try JSONSerialization.jsonObject(with: generic) as? [String: Any]
        precondition(Set(untouched?.keys.map { $0 } ?? []) == ["model", "messages", "stream"])
        #if VW_DEVELOPMENT
        let endpoint = URL(string: "http://example.test:13305")!
        let model = "loom-fun/Qwen-Qwen4-35B-A3B-loom"
        let arguments = ["LemonDevelopmentLoomEndpoint": endpoint.absoluteString, "LemonDevelopmentLoomModel": model]
        precondition(LemonInferenceProfile.developmentCapability(server: endpoint, model: model, arguments: arguments) == .greedyLoom)
        let other = URL(string: "http://another.test:13305")!
        precondition(LemonInferenceProfile.developmentCapability(server: other, model: model, arguments: arguments) == nil)
        precondition(LemonInferenceProfile.developmentCapability(server: endpoint, model: "same-family-other", arguments: arguments) == nil)
        precondition(LemonInferenceProfile.developmentCapability(server: endpoint, model: model, arguments: [:]) == nil)
        #endif
    }
}
