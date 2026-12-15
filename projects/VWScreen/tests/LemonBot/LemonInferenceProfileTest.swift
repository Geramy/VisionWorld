import Foundation

@main
enum LemonInferenceProfileTest {
    static func main() {
        for (question, expected) in [
            ("Where am I?", LemonInferenceProfile.world), ("How many players are nearby?", .world),
            ("Find Lantern Shore", .world), ("How are you?", .conversation),
            ("Make up a town nearby for my story", .imagination), ("Suggest a name for a village", .imagination)
        ] {
            precondition(LemonTurnIntent.classify([["role": "user", "content": question]]).profile == expected, question)
        }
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
        LemonInferenceProfile.world.apply(to: &payload, capability: .verifiedQwen4Nonthinking)
        precondition(payload["top_k"] as? Int == 20)
        LemonInferenceProfile.imagination.apply(to: &payload, capability: .verifiedQwen4Nonthinking)
        precondition(payload["top_k"] == nil)
    }
}
