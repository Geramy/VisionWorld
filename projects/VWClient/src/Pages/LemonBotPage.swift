import SwiftUI

extension MenuPage {
    static let lemonConversation = MenuPage(
        "lemon-conversation", title: "Lemon Bot", symbol: "waveform", isOnlyInWorld: true, isListed: false
    ) { LemonBotPage() }
}

private struct LemonBotPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var conversation: LemonConversation?

    var body: some View {
        Form {
            if let conversation {
                switch conversation.phase {
                case .transcribing, .thinking, .preparingVoice:
                    ProgressView { Text(verbatim: conversation.status) }
                default:
                    Text(verbatim: conversation.status)
                }
                if !conversation.lastAnswer.isEmpty { Text(verbatim: conversation.lastAnswer) }
                switch conversation.phase {
                case .ready, .failed:
                    if !conversation.memory.messages.isEmpty {
                        Button("Resume Conversation") { conversation.start(fresh: false) }
                    }
                    Button("Start Fresh") { conversation.start(fresh: true) }
                case .ended:
                    EmptyView()
                default:
                    Button("End Conversation") { conversation.end() }
                    Button("Start Fresh") { conversation.start(fresh: true) }
                }
            }
        }
        .formStyle(.grouped)
        .task(id: entrance.menu.lemonBot) {
            conversation?.end()
            let session = LemonConversation(engine: entrance.engine, bot: entrance.menu.lemonBot)
            conversation = session
            if session.memory.messages.isEmpty { session.start(fresh: true) }
            while !Task.isCancelled {
                session.checkVisit()
                try? await Task.sleep(for: .milliseconds(50))
            }
        }
        .onDisappear { conversation?.end() }
    }
}
