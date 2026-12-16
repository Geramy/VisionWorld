import Foundation

enum LemonadeToolSupport: Error { case unavailable }

enum LemonWorldTool: Equatable {
    case location, surroundings, selectedObject, land, nearbyPlayers, inventory, time, placeSearch(String)

    private static let tools: [(String, LemonWorldTool, String)] = [
        ("world_location", .location, "Where the player is and which way they are facing."),
        ("world_surroundings", .surroundings, "Nearby terrain and objects relative to the player's facing. Nearby does not mean visible."),
        ("world_selected_object", .selectedObject, "The object the player is pointing at. Ask which object they mean if the selection is unclear."),
        ("world_land", .land, "Known and permitted land facts for the player's current target or location."),
        ("world_nearby_players", .nearbyPlayers, "Number of nearby players, without identifying them."),
        ("world_inventory", .inventory, "Whether the player's currently available inventory view contains items."),
        ("world_time", .time, "The current time in this world."),
        ("world_place_search", .placeSearch(""), "Search for a place by name.")
    ]

    static var definitions: [[String: Any]] {
        tools.map { name, tool, description in
            let search = tool == .placeSearch("")
            let properties: [String: Any] = search ? ["query": ["type": "string", "maxLength": 80]] : [:]
            return ["type": "function", "function": [
                "name": name, "description": description,
                "parameters": ["type": "object", "properties": properties,
                               "required": search ? ["query"] : [], "additionalProperties": false]
            ]]
        }
    }

    static func parse(name: String, arguments: String) -> Self? {
        guard arguments.utf8.count <= 1024,
              let fields = (try? JSONSerialization.jsonObject(with: Data(arguments.utf8))) as? [String: Any],
              let tool = tools.first(where: { $0.0 == name })?.1 else { return nil }
        if tool == .placeSearch("") {
            guard fields.count == 1, let raw = fields["query"] as? String,
                  raw.rangeOfCharacter(from: .controlCharacters) == nil else { return nil }
            let query = raw.trimmingCharacters(in: .whitespaces)
            return query.isEmpty || query.utf8.count > 80 ? nil : .placeSearch(query)
        }
        return fields.isEmpty ? tool : nil
    }

    static func expectedWorldTool(_ question: String) -> Self? {
        let words = normalized(question)
        func has(_ fragments: String...) -> Bool { fragments.contains(where: words.contains) }
        if has(" land ", " parcel ") && has(" own", " belongs ", " access ", " can i ") { return .land }
        if has(" pointing at ", " looking at ", " who owns that ", " who owns this ") { return .selectedObject }
        let nearbySubject = has(" players ", " people ", " anyone ", " anybody ")
        if (nearbySubject && has(" next to me ", " can you see ", " do you see ")) || [" who is here ", " who else is here ", " who s here ", " who else s here ",
            " how many players are there ", " how many people are there "].contains(words) ||
            (nearbySubject && has(" near me ", " close to me ", " are nearby ", " players nearby ", " people nearby ", " anyone nearby ", " around here ", " are here ")) {
            return .nearbyPlayers
        }
        if [" what do you see ", " what can you see ", " what can you see right now ",
            " what do you see right now ", " what is next to me ", " what s next to me ",
            " what do you see around me ", " what is here ", " what s here ", " what can you tell me about this place "].contains(words) ||
            has(" describe my surroundings ", " describe the surroundings ", " describe what is around me ") {
            return .surroundings
        }
        if has(" ahead of me ", " behind me ", " in front of me ", " is nearby ", " s nearby ",
               " nearby objects ", " nearby players ", " nearby people ", " around me ", " close to me ") {
            return has(" players ", " people ", " anyone ", " anybody ") ? .nearbyPlayers : .surroundings
        }
        if has(" where am i ", " where are we ", " which city am i ", " am i facing ", " are we facing ") { return .location }
        if has(" my inventory ") { return .inventory }
        if has(" game time ", " time in the world ", " time is it in this world ", " time is it in the game ") { return .time }
        if has(" find a place ", " find the city ", " search for a place ", " find a city ", " where is the city ", " search nearby cities ") { return .placeSearch("") }
        if let query = placeQuery(question) { return .placeSearch(query) }
        return nil
    }

    static func placeQuery(_ question: String) -> String? {
        let trimmed = question.trimmingCharacters(in: .whitespacesAndNewlines.union(.punctuationCharacters))
        for prefix in ["find the city ", "where is the city ", "find a place called ", "find the place ",
                       "look for the city ", "can you find ", "could you find ", "find ", "where is ", "look for ",
                       "let’s explore ", "let's explore ", "can we explore ", "i want to explore ", "i’d like to explore ",
                       "i'd like to explore ", "explore ", "how do i get to ",
                       "how do i reach ", "how can i get to ", "take me to ", "directions to ",
                       "give me directions to "] {
            guard trimmed.lowercased().hasPrefix(prefix) else { continue }
            let query = String(trimmed.dropFirst(prefix.count)).trimmingCharacters(in: .whitespacesAndNewlines)
            let parts = query.split(whereSeparator: \.isWhitespace)
            let suffixes = ["shore", "sure", "square", "bay", "harbor", "harbour", "city", "village", "island", "falls", "park", "point"]
            let nameLike = parts.count > 1 && (query == query.capitalized || suffixes.contains(parts.last?.lowercased() ?? ""))
            let commonRequest = ["a ", "an ", "the ", "my ", "your ", "how ", "what ", "out ", "me ", "something "]
                .contains(where: query.lowercased().hasPrefix)
            let explicit = prefix.contains("city") || prefix.contains("place")
            let plainFind = (prefix == "find " || prefix.hasSuffix("you find ")) &&
                parts.count >= 1 && parts.count <= 4 && !query.contains(" for ") && !query.contains(" to ")
            let reference = ["it", "there", "that place", "that town", "that city"].contains(query.lowercased())
            let destination = (prefix.contains("explore") || prefix.contains("get to") ||
                prefix.contains("reach") || prefix.contains("take me") || prefix.contains("directions to")) &&
                parts.count >= 1 && parts.count <= 4 && !query.lowercased().contains(" with ")
            if (explicit || nameLike || plainFind || destination), !reference, !commonRequest, !query.isEmpty, query.utf8.count <= 80,
               query.rangeOfCharacter(from: .controlCharacters) == nil { return query }
        }
        return nil
    }

    static func worldSpeech(_ words: String) -> String {
        words.replacingOccurrences(of: #"\bgame\b"#, with: "world",
                                  options: [.regularExpression, .caseInsensitive])
    }

    enum SceneReply: Equatable {
        case overview, objects, orientation, players
        var tools: [LemonWorldTool] {
            switch self {
            case .overview: [.surroundings, .nearbyPlayers]
            case .objects: [.surroundings]
            case .orientation: [.location, .nearbyPlayers]
            case .players: [.nearbyPlayers]
            }
        }
    }

    static func sceneReply(for messages: [[String: String]]) -> SceneReply? {
        let questions = messages.filter { $0["role"] == "user" }.suffix(4)
        let refresh = [" and now ", " now "]
        let broad = [" what can you tell me ", " tell me more ", " what else ", " what else can you tell me "]
        for (index, question) in questions.reversed().enumerated() {
            guard let content = question["content"] else { return nil }
            let words = normalized(content)
            if refresh.contains(words) { continue }
            if broad.contains(words) {
                let earlier = questions.dropLast(index + 1)
                for previous in earlier.reversed() {
                    guard let old = previous["content"] else { break }
                    if (refresh + broad).contains(normalized(old)) { continue }
                    switch expectedWorldTool(old) {
                    case .surroundings, .nearbyPlayers, .location, .selectedObject, .land: return .orientation
                    default: return nil
                    }
                }
                return nil
            }
            switch expectedWorldTool(content) {
            case .surroundings:
                return asksAboutVisibility(content) || words == " what is here " || words == " what s here "
                    ? .overview : .objects
            case .nearbyPlayers: return .players
            case .location where index > 0: return .orientation
            default: return nil
            }
        }
        return nil
    }

    static func asksAboutVisibility(_ question: String) -> Bool {
        let words = normalized(question)
        return [" can you see ", " do you see ", " is visible "].contains(where: words.contains)
    }

    private static func normalized(_ question: String) -> String {
        var words = question.lowercased().split(whereSeparator: { !$0.isLetter }).joined(separator: " ")
        for prefix in ["okay so ", "ok so ", "okay ", "ok ", "please ", "tell me "] {
            if words.hasPrefix(prefix) && words.count > prefix.count { words.removeFirst(prefix.count) }
        }
        return " " + words + " "
    }

    #if VW_DEVELOPMENT
    var traceName: String { Self.tools.first(where: { $0.1.matches(self) })?.0 ?? "unknown" }
    #endif

    func matches(_ other: Self) -> Bool {
        if case .placeSearch = self, case .placeSearch = other { return true }
        return self == other
    }

    func isRequested(by question: String, expected: Self?) -> Bool {
        guard let expected, expected.matches(self) else { return false }
        if case .placeSearch(let query) = self {
            let tokens = question.lowercased().split(whereSeparator: { !$0.isLetter && !$0.isNumber })
            let pattern = query.lowercased().split(whereSeparator: { !$0.isLetter && !$0.isNumber })
            guard !pattern.isEmpty, pattern.count <= tokens.count else { return false }
            return (0...(tokens.count - pattern.count)).contains { start in
                tokens[start..<(start + pattern.count)].elementsEqual(pattern)
            }
        }
        return true
    }

    static func safeSpeech(_ words: String?) -> String? {
        guard let words, !words.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty else { return nil }
        let lowered = words.lowercased()
        let markers = ["<|tool_call", "<tool_call", "call:world_", "[tool_calls]", #""tool_calls""#]
        return markers.contains(where: lowered.contains) ? nil : worldSpeech(words)
    }

    static let unavailable = "Unknown or unavailable in this world."

    var needsScene: Bool {
        switch self {
        case .inventory, .time: false
        default: true
        }
    }

    func facts(scene: [String: String], inventoryCount: () -> Int?) -> String {
        let missing = Self.unavailable
        let value: String?
        switch self {
        case .location: value = scene["location"]
        case .surroundings: value = scene["surroundings"]
        case .selectedObject: value = scene["selected"]
        case .land: value = scene["land"]
        case .nearbyPlayers: value = scene["players"]
        case .inventory: value = inventoryCount().map {
            $0 == 0 ? "Your open inventory folder is empty."
                : "You have \($0) \($0 == 1 ? "item" : "items") listed in your open inventory folder."
        }
        case .placeSearch: value = scene["places"]
        case .time: value = nil
        }
        return value.flatMap { $0.isEmpty ? nil : String($0.prefix(1200)) } ?? missing
    }

    struct Call: Decodable {
        struct Function: Decodable { let name: String; let arguments: String }
        let id: String
        let type: String
        let function: Function

        var tool: LemonWorldTool? {
            guard type == "function", !id.isEmpty, id.utf8.count <= 128 else { return nil }
            return LemonWorldTool.parse(name: function.name, arguments: function.arguments)
        }

        var message: [String: Any] {
            ["id": id, "type": type, "function": ["name": function.name, "arguments": function.arguments]]
        }
    }

    struct Reply: Decodable {
        let content: String?
        let calls: [Call]?
        private enum CodingKeys: String, CodingKey { case content, calls = "tool_calls" }
    }
}
