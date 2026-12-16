import Foundation

@main
enum Selection {
    static func main() async throws {
        precondition(Lemonade.origin("https://host.example:13305")?.host == "host.example")
        precondition(Lemonade.origin("file:///tmp") == nil)
        precondition(Lemonade.origin("http://name:pass@host.example") == nil)
        precondition(Lemonade.origin("http://host.example/other") == nil)
        let list = Data(#"{"data":[{"id":"a","labels":["chat"]},{"id":"b","labels":["tts"]}]}"#.utf8)
        let models = try Lemonade.chatModels(list)
        precondition(models == ["a"])
        let installed = Data(#"{"data":[{"id":"kokoro-v1","downloaded":true}]}"#.utf8)
        let missingKokoro = Data(#"{"data":[{"id":"kokoro-v1","downloaded":false}]}"#.utf8)
        let kokoroAvailable = try Lemonade.supportsKokoro(installed)
        let kokoroMissing = try Lemonade.supportsKokoro(missingKokoro)
        precondition(kokoroAvailable && !kokoroMissing)

        await checkWarmup()

        let packet = Data(#"{"service":"lemonade","hostname":"desk","url":"http://192.0.2.1:13305/api/v1/"}"#.utf8)
        precondition(LemonMachine.beacon(packet, from: "192.0.2.1")?.name == "desk")
        precondition(LemonMachine.beacon(packet, from: "192.0.2.2") == nil)
        precondition(LemonMachine.beacon(Data(), from: "192.0.2.1") == nil)
        let missing = URL(string: "nexus://peer/unknown/v1/models")!
        do {
            _ = try await LemonNetwork.shared.resolve(missing)
            fatalError("An unknown node must never select another machine")
        } catch URLError.cannotConnectToHost {}
        let local = URL(string: "http://localhost:13305/v1/models")!
        let resolved = try await LemonNetwork.shared.resolve(local)
        precondition(resolved == local)
    }
    @MainActor static func checkWarmup() async {
        let endpoint = URL(string: "https://example.test")!
        let model = "Bonsai-8B-gguf"
        let machine = Lemonade(server: endpoint, model: model, voice: "system", capability: .lemonLlama)
        let catalog = Data(#"{"data":[{"id":"Bonsai-8B-gguf","downloaded":true,"labels":["chat"],"owned_by":"lemonade","recipe":"llamacpp"}]}"#.utf8)
        let idle = Data(#"{"status":"ok","version":"1","all_models_loaded":[]}"#.utf8)
        let busy = Data(#"{"status":"ok","version":"1","all_models_loaded":[{"model_name":"other","is_busy":true}]}"#.utf8)
        let already = Data(#"{"status":"ok","version":"1","all_models_loaded":[{"model_name":"Bonsai-8B-gguf"}]}"#.utf8)
        for (health, invalidateAfter, expected) in [
            (idle, "", ["models", "health", "load"]),
            (idle, "models", ["models"]),
            (idle, "health", ["models", "health"]),
            (busy, "", ["models", "health"]),
            (already, "", ["models", "health"]),
            (Data(), "", ["models", "health"])
        ] {
            var valid = true
            var requests: [String] = []
            await machine.warmIfIdle(allowed: { valid }) { url, body in
                precondition(url.host == endpoint.host)
                let route = url.lastPathComponent
                requests.append(route)
                if route == invalidateAfter { valid = false }
                if route == "load" {
                    let data = try JSONSerialization.jsonObject(with: body!) as? [String: String]
                    precondition(data == ["model_name": model])
                } else { precondition(body == nil) }
                return route == "models" ? catalog : health
            }
            precondition(requests == expected)
        }
        let cancelled = Task { @MainActor in
            withUnsafeCurrentTask { $0?.cancel() }
            await machine.warmIfIdle(allowed: { true }) { _, _ in
                preconditionFailure("Cancelled warmup contacted the machine")
            }
        }
        await cancelled.value
    }
}
