import SwiftUI

extension MenuPage {
    static let chat = MenuPage("chat", title: "Chat", symbol: "bubble.left.and.bubble.right", isOnlyInWorld: true) {
        ChatPage()
    }
}

private struct ChatPage: View {
    @Environment(Entrance.self) private var entrance

    private var engine: VWWorldEngine { entrance.engine }

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.5)) { time in
            if engine.isConnected {
                connected.tellProblems(of: engine.friends, at: time.date)
            } else {
                NotConnectedView(about: "You can write to others once you are connected.")
            }
        }
    }

    @ViewBuilder
    private var connected: some View {
        if let audience = entrance.menu.conversation {
            VStack(spacing: 0) {
                ConversationHeader(audience: audience)
                Divider()
                ConversationView(
                    audience: audience, isGuest: engine.friends.isGuest,
                    lines: engine.chat.lines(with: audience))
            }
        } else {
            ConversationList()
        }
    }
}
