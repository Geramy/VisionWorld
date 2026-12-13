import SwiftUI

/// Whom a conversation is with, the way back, and what can be done with a group.
struct ConversationHeader: View {
    let audience: VWAudience

    @Environment(Entrance.self) private var entrance
    @State private var isEnding = false

    var body: some View {
        HStack {
            Button("All conversations", systemImage: "chevron.left") { entrance.menu.conversation = nil }
                .labelStyle(.iconOnly)
            title.font(.headline)
            Spacer()
            if let group {
                options(for: group)
            }
        }
        .padding()
    }

    private var title: Text {
        switch audience.kind {
        case .friend: Text(verbatim: friend?.name ?? "")
        case .group: Text(verbatim: group?.name ?? "")
        default: Text("Everyone nearby")
        }
    }

    private var friend: VWFriend? {
        entrance.engine.friends.everyone.first { $0.person == audience.number }
    }

    private var group: VWGroup? {
        guard audience.kind == .group else { return nil }
        return entrance.engine.friends.groups.all.first {
            $0.number == audience.number && !$0.isInvitation
        }
    }

    private func options(for group: VWGroup) -> some View {
        let groups = entrance.engine.friends.groups
        return Menu("Group", systemImage: "ellipsis") {
            if group.isHead {
                Menu("Invite a friend") {
                    ForEach(entrance.engine.friends.everyone.filter { $0.state == .friends }, id: \.person) { friend in
                        Button { groups.invite(friend.person, to: group.number) } label: { Text(verbatim: friend.name) }
                    }
                }
                Button("End the group", role: .destructive) { isEnding = true }
            } else {
                Button("Leave the group", role: .destructive) {
                    groups.leave(group.number)
                    entrance.menu.conversation = nil
                }
            }
        }
        .confirmationDialog("End the group for everyone?", isPresented: $isEnding) {
            Button("End the group", role: .destructive) {
                groups.end(group.number)
                entrance.menu.conversation = nil
            }
        }
    }
}

extension VWAudience {
    static let nearby = VWAudience(kind: .nearby, number: 0)
}
