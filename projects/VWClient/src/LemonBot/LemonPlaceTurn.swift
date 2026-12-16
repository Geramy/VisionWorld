import Foundation

struct LemonPlaceTurn {
    var query: String?
    let list: Bool
    let other: Bool
    let source: Bool
    let route: Bool
    let wantsLookup: Bool

    static func make(from messages: [[String: String]]) -> Self? {
        let questions = messages.filter { $0["role"] == "user" }.suffix(5)
        guard let question = questions.last?["content"], var turn = recognize(question) else { return nil }
        if turn.query == nil && (turn.other || turn.route) {
            for previous in questions.dropLast().reversed() {
                guard let old = previous["content"], let prior = recognize(old) else { break }
                if let query = prior.query { turn.query = query; break }
            }
        }
        return turn
    }

    static func asksForRoute(_ question: String) -> Bool {
        ["how do i get", "how would i get", "how can i get", "how do i reach",
         "directions to", "show me the way", "take me to", "go there", "explore"].contains(where: question.contains)
    }

    private static func recognize(_ text: String) -> Self? {
        let question = text.lowercased().replacingOccurrences(of: "’", with: "'")
        if ["invent ", "imagine ", "make up ", "write a story", "tell a story", "fictional"].contains(where: question.contains) {
            return nil
        }
        let query = LemonWorldTool.placeQuery(text)
        let list = ["nearby towns", "nearby cities", "nearby places", "other towns", "other cities", "other places",
                    "places nearby", "towns nearby", "cities nearby"].contains(where: question.contains)
        let other = ["other towns", "other cities", "other places", "other nearby", "else nearby"].contains(where: question.contains)
        let source = ["how did you find", "where did you get", "how do you know", "where do those names",
                      "where did those names", "how were they named"].contains(where: question.contains)
        let route = asksForRoute(question)
        let placeMention = ["town", "city", "place"].contains(where: question.contains)
        guard query != nil || list || (source && placeMention) ||
            (route && (placeMention || ["there", "reach it", "explore it"].contains(where: question.contains))) else {
            return nil
        }
        return .init(query: query, list: list, other: other, source: source, route: route, wantsLookup: query != nil)
    }

    func reply(using facts: [String: String], unknown: String) -> String {
        var sentences: [String] = []
        let exact = facts["matchedPlace"].flatMap { $0.isEmpty ? nil : $0 }
        if wantsLookup || (route && query != nil) {
            if let answer = facts["places"], !answer.isEmpty { sentences.append(answer) }
            else { sentences.append(unknown) }
        }
        if list {
            let raw = (facts["nearbyPlaces"] ?? "").split(whereSeparator: \.isNewline).map(String.init)
            var seen = Set<String>()
            let names = raw.filter { name in
                let key = name.lowercased()
                return (!other || key != exact?.lowercased()) && seen.insert(key).inserted
            }.prefix(3)
            if names.isEmpty { sentences.append(other ? "I don’t know of any other nearby towns." : "I don’t know of any nearby towns.") }
            else { sentences.append("Nearby towns I know include " + names.formatted(.list(type: .and)) + ".") }
        }
        if source { sentences.append("Those names come from the nearby town records this world shares with me.") }
        if route && (exact != nil || query == nil) {
            sentences.append(query == nil ? "Which place do you mean? I don’t have a verified route."
                                          : "I don’t have a verified route there. You can check your map.")
        }
        return sentences.isEmpty ? unknown : sentences.joined(separator: " ")
    }
}
