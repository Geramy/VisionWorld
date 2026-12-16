import SwiftUI

/// The bar above a conversation: the way back to all of them, whom it is with, and what can
/// be done with a group. It takes the place of the way back to the menu.
struct ConversationBar: ViewModifier {
    let audience: VWAudience

    @Environment(Entrance.self) private var entrance
    @State private var isEnding = false

    func body(content: Content) -> some View {
        #if os(macOS)
        VStack(spacing: 0) {
            HStack(spacing: 10) {
                Button { entrance.menu.conversation = nil } label: {
                    Image(systemName: "chevron.left")
                        .font(.body.weight(.semibold))
                        .frame(width: 28, height: 28)
                        .background(.white.opacity(0.08), in: .circle)
                }
                .buttonStyle(.plain)
                .help("All conversations")
                .accessibilityLabel("All conversations")
                title
                    .font(.headline)
                    .lineLimit(1)
                Spacer()
                if let group {
                    options(for: group)
                        .menuStyle(.borderlessButton)
                        .fixedSize()
                }
                Button { entrance.closeMenu() } label: {
                    Image(systemName: "xmark")
                        .font(.caption.weight(.bold))
                        .foregroundStyle(.secondary)
                        .frame(width: 26, height: 26)
                        .background(.white.opacity(0.08), in: .circle)
                }
                .buttonStyle(.plain)
                .help("Close menu")
                .accessibilityLabel("Close menu")
            }
            .padding(.horizontal, 16)
            .padding(.vertical, 12)
            Divider()
            content
        }
        #else
        content
            .navigationTitle(title)
            .navigationBarBackButtonHidden()
            .toolbar {
                ToolbarItem(placement: .navigation) {
                    Button("All conversations", systemImage: "chevron.left") { entrance.menu.conversation = nil }
                }
                if let group {
                    ToolbarItem(placement: .primaryAction) { options(for: group) }
                }
            }
        #endif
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

    var id: String { "\(kind.rawValue) \(number)" }
}
