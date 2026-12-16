import Foundation

enum LemonWorldReference: Equatable {
    case playerIdentity, nearestObject, objectPurpose
    case nameRecall(String?), reality(String?), fictionalRoute(String?)

    static func resolve(_ messages: [[String: String]]) -> Self? {
        let exchanges = Array(messages.suffix(9))
        let question = exchanges.last?["content"] ?? ""
        let words = normalized(question)
        if words.contains(" player s name ") || words.contains(" players names ") { return .playerIdentity }
        if isNearest(words) { return .nearestObject }
        let earlier = exchanges.dropLast()
        if (words.contains(" used for ") || words.contains(" purpose ") || words == " what does it do "),
           let prior = earlier.last(where: { $0["role"] == "user" })?["content"],
           isNearest(normalized(prior)) {
            return .objectPurpose
        }
        // Bind a candidate only to the assistant's reply to an explicit fictional naming turn.
        for index in earlier.indices.reversed() where earlier[index]["role"] == "user" {
            let previous = normalized(earlier[index]["content"] ?? "")
            let naming = previous.contains(" name ") && [" town ", " city ", " village ", " place "].contains(where: previous.contains) && (previous.contains(" make up ") ||
                previous.contains(" invent ") || previous.contains(" fictional "))
            if naming {
                let next = index + 1
                let offer = earlier.indices.contains(next) && earlier[next]["role"] == "assistant"
                    ? earlier[next]["content"] : nil
                let name = offer.flatMap(candidate)
                if isReality(words) { return .reality(name) }
                if words.contains(" name ") && (words.contains(" suggest ") || words.contains(" made up ") || words.contains(" did you invent ")) {
                    return .nameRecall(offer)
                }
                if isRoute(words) { return .fictionalRoute(name) }
                break
            }
            if !isReality(previous) && !isRoute(previous) { break }
        }
        return nil
    }

    private static func isNearest(_ words: String) -> Bool {
        if [" what s closest to me ", " what is closest to me ",
            " what s nearest to me ", " what is nearest to me "].contains(words) { return true }
        return (words.contains(" closest ") || words.contains(" nearest ")) &&
            (words.contains(" object ") || words.contains(" thing "))
    }

    private static func isReality(_ words: String) -> Bool {
        words == " is it real " || words == " is that real " ||
            words.contains(" real place ") || words.contains(" real town ")
    }

    private static func isRoute(_ words: String) -> Bool {
        LemonPlaceTurn.asksForRoute(words) && (words.hasSuffix(" there ") || words.hasSuffix(" it "))
    }

    private static func normalized(_ text: String) -> String {
        " " + text.lowercased().split(whereSeparator: { !$0.isLetter }).joined(separator: " ") + " "
    }

    static func shortRecall(_ answer: String) -> String {
        let text = answer.replacingOccurrences(of: "“", with: "\"").replacingOccurrences(of: "”", with: "\"")
        let fields = text.components(separatedBy: "\"")
        let names = fields.indices.dropFirst().filter { $0 % 2 == 1 && $0 < fields.count - 1 }
            .map { fields[$0] }.filter { !$0.isEmpty && $0.count <= 80 }
        if !names.isEmpty { return names.formatted(.list(type: .or)) + "." }
        return candidate(answer).map { $0 + "." } ?? answer
    }

    private static func candidate(_ answer: String) -> String? {
        let straight = answer.replacingOccurrences(of: "“", with: "\"").replacingOccurrences(of: "”", with: "\"")
        let fields = straight.components(separatedBy: "\"")
        let name = fields.count == 3 ? fields[1] : straight.trimmingCharacters(in: .whitespacesAndNewlines.union(.punctuationCharacters))
        guard (fields.count == 3 || name == name.capitalized), name.utf8.count <= 80,
              (1...5).contains(name.split(separator: " ").count),
              name.allSatisfy({ $0.isLetter || $0 == " " || $0 == "-" || $0 == "'" }) else { return nil }
        return name
    }
}
