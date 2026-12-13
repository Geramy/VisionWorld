import Foundation

/// What the sign in the world says to a newcomer.
extension VWFirstStep {
    var words: String? {
        switch self {
        case .walk: Self.walkWords
        case .openMenu: Self.menuWords
        case .done: "That is all you need. Have fun!"
        default: nil
        }
    }

    var symbol: String {
        switch self {
        case .openMenu: "line.3.horizontal.circle"
        case .done: "checkmark.circle"
        default: "figure.walk"
        }
    }

    #if os(visionOS)
    private static var walkWords: String {
        let hands = ["right": "your right hand", "either": "one hand"]
        let hand = hands[UserDefaults.standard.string(forKey: "WalkWith") ?? ""] ?? "your left hand"
        return "Pinch with \(hand) and hold. You walk where your head points, until you let go."
    }
    private static let menuWords = """
        Look at the round button at the lower left and pinch briefly. The menu comes out along the bottom. \
        Pinch an item to open its page.
        """
    #elseif os(macOS)
    private static let walkWords = "Hold W to walk. Drag to look around."
    private static let menuWords = "Now press Esc to open the menu."
    #else
    private static let walkWords = "Push your left thumb up to walk. Drag on the right to look around."
    private static let menuWords = "Now touch the round button with three lines to open the menu."
    #endif
}
