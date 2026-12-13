import SwiftUI

/// Everyone whom the player can write to, and invitations to groups.
struct ConversationList: View {
    @Environment(Entrance.self) private var entrance
    @State private var isNaming = false
    @State private var name = ""

    var body: some View {
        let friends = entrance.engine.friends
        let groups = entrance.engine.friends.groups
        Form {
            row(.nearby) { Text("Everyone nearby") }
            Section("Friends") {
                let all = friends.everyone.filter { $0.state == .friends }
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
                    Button("New group", systemImage: "plus") { isNaming = true }
                }
            }
        }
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

    private func row(_ audience: VWAudience, @ViewBuilder title: () -> some View) -> some View {
        Button {
            entrance.menu.conversation = audience
        } label: {
            LabeledContent {
                let unread = entrance.engine.chat.unread(with: audience)
                if unread > 0 {
                    Text("\(unread) new").foregroundStyle(.tint)
                }
            } label: {
                title()
            }
        }
    }

    private func invitation(to group: VWGroup, in groups: VWGroups) -> some View {
        LabeledContent {
            HStack(spacing: 16) {
                Button("Join") { groups.join(group.number) }
                    .buttonStyle(.borderedProminent)
                Button("No") { groups.leave(group.number) }
            }
            .buttonStyle(.bordered)
        } label: {
            Text(verbatim: group.name)
            Text("You are invited")
        }
    }
}
