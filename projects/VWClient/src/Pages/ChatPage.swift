import SwiftUI

extension MenuPage {
    static let chat = MenuPage("chat", title: "Chat", symbol: "bubble.left.and.bubble.right", isOnlyInWorld: true) {
        ChatPage()
    }
}

private struct ChatPage: View {
    @Environment(Entrance.self) private var entrance

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.5)) { _ in
            if entrance.engine.isConnected {
                ConversationView(
                    audience: .nearby, isGuest: entrance.engine.friends.isGuest,
                    lines: entrance.engine.chat.lines(with: .nearby))
            } else {
                ContentUnavailableView(
                    LocalizedStringKey(entrance.engine.connectionText), systemImage: "wifi.slash",
                    description: Text("You can write to others once you are connected."))
            }
        }
    }
}

extension VWAudience {
    static let nearby = VWAudience(kind: .nearby, number: 0)
}
