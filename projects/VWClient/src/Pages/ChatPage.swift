import SwiftUI

extension MenuPage {
    static let chat = MenuPage("chat", title: "Chat", symbol: "bubble.left.and.bubble.right", isOnlyInWorld: true, hasOwnTitle: true) {
        ChatPage()
    }
}

private struct ChatPage: View {
    @Environment(Entrance.self) private var entrance

    private var engine: VWWorldEngine { entrance.engine }

    var body: some View {
        @Bindable var menu = entrance.menu
        TimelineView(.periodic(from: .now, by: 0.5)) { time in
            if engine.isConnected {
                connected.tellProblems(of: engine, at: time.date)
            } else {
                NotConnectedView(about: "You can write to others once you are connected.")
                    #if !os(macOS)
                    .navigationTitle("Chat")
                    #endif
            }
        }
        .sheet(item: $menu.reported) {
            ReportView(person: $0, audience: VWAudience(kind: .nearby, number: 0))
        }
    }

    @ViewBuilder
    private var connected: some View {
        if let audience = entrance.menu.conversation {
            ConversationView(
                audience: audience, isGuest: engine.friends.isGuest,
                lines: engine.chat.lines(with: audience)
            )
            .modifier(ConversationBar(audience: audience))
            // What somebody has begun to write to one never goes to another.
            .id(audience.id)
        } else {
            ConversationList()
                #if !os(macOS)
                .navigationTitle("Chat")
                #endif
        }
    }
}
