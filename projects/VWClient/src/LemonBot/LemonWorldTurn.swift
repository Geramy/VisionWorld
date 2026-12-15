import Foundation

@MainActor
enum LemonWorldTurn {
    static func answer(using machine: Lemonade, messages: [[String: String]], engine: VWWorldEngine, current: () -> Bool) async throws -> String {
        let unknown = String(localized: "I don't have enough information about that in this world.")
        let intent = LemonTurnIntent.classify(messages)
        if case .world(.place(let place)) = intent {
            #if VW_DEVELOPMENT
            LemonDevelopmentTrace.active?.decision(["local world_place_search"])
            #endif
            let facts = try await readWorld(engine: engine, current: current, land: false, search: place.query ?? "")
            guard current() else { throw CancellationError() }
            return place.reply(using: facts, unknown: unknown)
        }
        if case .world(.scene(let sceneReply)) = intent {
            #if VW_DEVELOPMENT
            LemonDevelopmentTrace.active?.decision(sceneReply.tools.map { "local \($0.traceName)" })
            #endif
            let scene = try await readWorld(engine: engine, current: current, land: false, search: "")
            guard current() else { throw CancellationError() }
            let facts = sceneReply.tools.compactMap { tool -> String? in
                let fact = tool.facts(scene: scene, inventoryCount: { nil })
                return fact == LemonWorldTool.unavailable ? nil : LemonWorldTool.safeSpeech(fact)
            }.joined(separator: " ")
            if facts.isEmpty {
                #if VW_DEVELOPMENT
                LemonDevelopmentTrace.active?.decision(["local facts unavailable"])
                #endif
                return unknown
            }
            if LemonWorldTool.asksAboutVisibility(messages.last?["content"] ?? "") {
                return String(localized: "I can’t verify what’s visible.") + " " + facts
            }
            return facts
        }
        let initial: [[String: Any]] = messages
        let question = messages.last?["content"] ?? ""
        let expected: LemonWorldTool?
        if case .world(.fact(let fact)) = intent { expected = fact }
        else { expected = nil }
        if expected == .time { return String(localized: "I don’t have a clock for this world.") }
        if expected == .inventory {
            let facts = LemonWorldTool.inventory.facts(scene: [:], inventoryCount: { inventoryCount(engine) })
            return facts == LemonWorldTool.unavailable
                ? String(localized: "I don’t have an open inventory folder to read.") : facts
        }
        let first: LemonWorldTool.Reply
        do {
            first = try await machine.worldChat(initial, offerTools: expected != nil, profile: intent.profile)
        } catch LemonadeToolSupport.unavailable {
            #if VW_DEVELOPMENT
            LemonDevelopmentTrace.active?.decision(["tools unavailable"])
            #endif
            guard current() else { throw CancellationError() }
            if expected != nil { return unknown }
            let fallback = initial + [["role": "system", "content":
                "Tools are unavailable. For current world facts say you do not know. Answer ordinary questions normally."]]
            let response = try await machine.worldChat(fallback, offerTools: false, profile: intent.profile)
            return LemonWorldTool.safeSpeech(response.content) ?? unknown
        }
        guard current() else { throw CancellationError() }
        guard let calls = first.calls, !calls.isEmpty else {
            #if VW_DEVELOPMENT
            LemonDevelopmentTrace.active?.decision([expected == nil ? "chat" : "grounded fallback"])
            #endif
            if let expected { return try await groundedFallback(expected, unknown: unknown, engine: engine, current: current) }
            return LemonWorldTool.safeSpeech(first.content) ?? unknown
        }
        guard calls.count <= 4, Set(calls.map(\.id)).count == calls.count,
              calls.allSatisfy({ $0.tool != nil }) else {
            #if VW_DEVELOPMENT
            LemonDevelopmentTrace.active?.decision(["invalid tool call"])
            #endif
            return unknown
        }

        let tools = calls.compactMap(\.tool)
        guard tools.allSatisfy({ $0.isRequested(by: question, expected: expected) }) else {
            #if VW_DEVELOPMENT
            LemonDevelopmentTrace.active?.decision(["tool not requested"])
            #endif
            if let expected { return try await groundedFallback(expected, unknown: unknown, engine: engine, current: current) }
            return unknown
        }
        #if VW_DEVELOPMENT
        LemonDevelopmentTrace.active?.decision(tools.map(\.traceName))
        #endif
        let searches = tools.compactMap { tool -> String? in
            if case .placeSearch(let query) = tool { return query }
            return nil
        }
        guard Set(searches).count <= 1 else { return unknown }
        let scene = tools.contains(where: \.needsScene)
            ? try await readWorld(engine: engine, current: current, land: tools.contains(.land), search: searches.first ?? "") : [:]
        guard current() else { throw CancellationError() }
        var exchange = initial
        exchange.append(["role": "assistant", "content": NSNull(), "tool_calls": calls.map(\.message)])
        for (call, tool) in zip(calls, tools) {
            let facts = tool.facts(scene: scene, inventoryCount: { inventoryCount(engine) })
            guard facts != LemonWorldTool.unavailable else { return unknown }
            if tool == .selectedObject, facts.hasPrefix("No clear object") {
                return String(localized: "Which object do you mean?")
            }
            exchange.append(["role": "tool", "tool_call_id": call.id, "content": facts])
        }
        let reply = try await machine.worldChat(exchange, offerTools: false, profile: intent.profile)
        return reply.calls?.isEmpty == false ? unknown : LemonWorldTool.safeSpeech(reply.content) ?? unknown
    }

    private static func groundedFallback(_ tool: LemonWorldTool, unknown: String, engine: VWWorldEngine, current: () -> Bool) async throws -> String {
        // Search needs the player's validated query, which this fallback does not have.
        if case .placeSearch = tool { return unknown }
        let scene = tool.needsScene ? try await readWorld(engine: engine, current: current, land: tool == .land, search: "") : [:]
        guard current() else { throw CancellationError() }
        let facts = tool.facts(scene: scene, inventoryCount: { inventoryCount(engine) })
        if tool == .selectedObject, facts.hasPrefix("No clear object") {
            return String(localized: "Which object do you mean?")
        }
        return facts == LemonWorldTool.unavailable ? unknown : LemonWorldTool.safeSpeech(facts) ?? unknown
    }

    private static func readWorld(engine: VWWorldEngine, current: () -> Bool, land: Bool, search: String) async throws -> [String: String] {
        let request = UInt64.random(in: 1...UInt64.max)
        guard VWRequestLemonWorld(engine, request, land, search) else { return [:] }
        let deadline = ContinuousClock.now + .seconds(1)
        var partial: [String: String] = [:]
        while current(), ContinuousClock.now < deadline {
            if let facts = VWReadLemonWorld(engine, request) {
                if !land || facts["land"]?.isEmpty == false { return facts }
                partial = facts
            }
            try await Task.sleep(for: .milliseconds(25))
        }
        return partial
    }

    private static func inventoryCount(_ engine: VWWorldEngine) -> Int? {
        guard let view = engine.inventory.view(after: nil, sort: .name), view.isConnected,
              !view.isGuest, view.isComplete, !view.isInTrash, !view.isSearch else { return nil }
        return view.entries.count
    }

}
