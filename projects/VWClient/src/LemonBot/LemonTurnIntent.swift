import Foundation

enum LemonTurnIntent {
    enum WorldRequest {
        case reference(LemonWorldReference)
        case place(LemonPlaceTurn)
        case scene(LemonWorldTool.SceneReply)
        case fact(LemonWorldTool)
    }

    case world(WorldRequest)
    case conversation
    case imagination

    var profile: LemonInferenceProfile {
        switch self {
        case .world: .world
        case .conversation: .conversation
        case .imagination: .imagination
        }
    }

    static func classify(_ messages: [[String: String]]) -> Self {
        let question = messages.last?["content"] ?? ""
        let words = " " + question.lowercased().split(whereSeparator: { !$0.isLetter }).joined(separator: " ") + " "
        let imaginative = [" invent ", " imagine ", " pretend ", " make up ", " write a story ",
                           " tell a story ", " tell me a story ", " fictional ", " suggest a name "]
        if let reference = LemonWorldReference.resolve(messages) { return .world(.reference(reference)) }
        if imaginative.contains(where: words.contains) { return .imagination }
        if let place = LemonPlaceTurn.make(from: messages) { return .world(.place(place)) }
        if let scene = LemonWorldTool.sceneReply(for: messages) { return .world(.scene(scene)) }
        if let tool = LemonWorldTool.expectedWorldTool(question) { return .world(.fact(tool)) }
        return .conversation
    }
}
