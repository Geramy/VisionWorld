import SwiftUI

/// Everyone whom the player can write to, and invitations to groups.
struct ConversationList: View {
    @Environment(Entrance.self) private var entrance
    @State private var isNaming = false
    @State private var name = ""

    var body: some View {
        let friends = entrance.engine.friends
        let groups = entrance.engine.friends.groups
        let all = friends.everyone.filter { $0.state == .friends }
        Form {
            row(.nearby) { Text("Everyone nearby") }
            Section("Friends") {
                ForEach(all, id: \.person) { friend in
                    row(VWAudience(kind: .friend, number: friend.person)) { Text(verbatim: friend.name) }
                }
                if all.isEmpty {
                    Text("You can write to your friends here, wherever they are.")
                        .foregroundStyle(.secondary)
                }
            }
            if !friends.isGuest {
                Section("Groups") {
                    ForEach(groups.all, id: \.number) { group in
                        if group.isInvitation {
                            invitation(to: group, in: groups)
                        } else {
                            row(VWAudience(kind: .group, number: group.number)) { Text(verbatim: group.name) }
                        }
                    }
                    Button("New group", systemImage: "plus", action: nameGroup)
                        .controllerMenuAction("new-group", activate: nameGroup)
                }
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.chat.id,
                                  rows: [VWAudience.nearby.id] + all.map { VWAudience(kind: .friend, number: $0.person).id }
                                    + (friends.isGuest ? [] : groupRows(groups.all)))
        .alert("New group", isPresented: $isNaming) {
            TextField("Name", text: $name)
            Button("Cancel", role: .cancel) { name = "" }
            Button("Create") {
                groups.found(name)
                name = ""
            }
        }
        .phoneMayType(
            into: $name, while: isNaming,
            PhoneField(label: "Name of the group", button: .done) {
                groups.found(name)
                name = ""
                isNaming = false
            })
    }

    private func nameGroup() { isNaming = true }

    private func groupRows(_ groups: [VWGroup]) -> [String] {
        groups.flatMap { group in
            group.isInvitation ? ["join-\(group.number)", "decline-\(group.number)"]
                : [VWAudience(kind: .group, number: group.number).id]
        } + ["new-group"]
    }

    private func row(_ audience: VWAudience, @ViewBuilder title: () -> some View) -> some View {
        let open = { entrance.menu.conversation = audience }
        return Button(action: open) {
            LabeledContent {
                let unread = entrance.engine.chat.unread(with: audience)
                if unread > 0 {
                    Text("\(unread) new").foregroundStyle(.tint)
                }
            } label: {
                title()
            }
        }
        .controllerMenuAction(audience.id, activate: open)
    }

    private func invitation(to group: VWGroup, in groups: VWGroups) -> some View {
        let join = { groups.join(group.number) }
        let decline = { groups.leave(group.number) }
        return LabeledContent {
            HStack(spacing: 16) {
                Button("Join", action: join)
                    .buttonStyle(.borderedProminent)
                    .controllerMenuAction("join-\(group.number)", activate: join)
                Button("No", action: decline)
                    .controllerMenuAction("decline-\(group.number)", activate: decline)
            }
            .buttonStyle(.bordered)
        } label: {
            Text(verbatim: group.name)
            Text("You are invited")
        }
    }
}
