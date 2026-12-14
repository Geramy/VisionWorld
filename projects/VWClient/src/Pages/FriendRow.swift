import SwiftUI

/// A friend, where they are, and what they may know of the player.
struct FriendRow: View {
    let person: VWFriend
    let friends: VWFriends

    static func controllerRows(_ person: VWFriend, expanded: Bool) -> [String] {
        let id = person.person
        return ["friend-details-\(id)", "friend-write-\(id)"] + (person.canBeVisited ? ["friend-visit-\(id)"] : [])
            + (expanded ? ["friend-openness-\(id)", "friend-remove-\(id)", "friend-block-\(id)"] : [])
    }

    @Environment(Entrance.self) private var entrance
    @Binding var isOpen: Bool
    @State private var isBlocking = false

    var body: some View {
        DisclosureGroup(isExpanded: $isOpen) {
            OpennessPicker(
                title: "They may know", openness: person.openness, hasDefault: true,
                controllerID: "friend-openness-\(person.person)"
            ) { friends.open($0, to: person.person) }
            HStack(spacing: 16) {
                let remove = { friends.end(person.person) }
                let block = { isBlocking = true }
                Button("Remove friend", role: .destructive, action: remove)
                    .controllerMenuAction("friend-remove-\(person.person)", activate: remove)
                Button("Block", role: .destructive, action: block)
                    .controllerMenuAction("friend-block-\(person.person)", activate: block)
            }
            .asksToBlock(person, in: friends, isPresented: $isBlocking)
        } label: {
            HStack {
                Circle()
                    .fill(person.isHere ? .green : .secondary)
                    .frame(width: 10, height: 10)
                    .accessibilityHidden(true)
                VStack(alignment: .leading) {
                    Text(person.name)
                    // Someone else named the city, so it must not be read as markup.
                    Text(verbatim: person.whereabouts)
                        .font(.callout)
                        .foregroundStyle(.secondary)
                }
                Spacer()
                Button("Write", action: write)
                    .controllerMenuAction("friend-write-\(person.person)", activate: write)
                if person.canBeVisited {
                    Button("Go to", action: go)
                        .controllerMenuAction("friend-visit-\(person.person)", activate: go)
                }
            }
            .controllerMenuToggle("friend-details-\(person.person)", value: $isOpen)
        }
    }

    private func write() {
        entrance.menu.conversation = VWAudience(kind: .friend, number: person.person)
        entrance.openMenu("chat")
    }

    private func go() { friends.go(to: person.person) }
}

extension View {
    /// Asks first, as it also ends a friendship.
    func asksToBlock(
        _ person: VWFriend, in friends: VWFriends, isPresented: Binding<Bool>
    ) -> some View {
        confirmationDialog("Block \(person.name)?", isPresented: isPresented) {
            Button("Block", role: .destructive) {
                friends.block(person.person, name: person.name)
            }
        } message: {
            Text("You will no longer see or hear each other's messages. They are not told.")
        }
    }
}

struct OpennessPicker: View {
    let title: LocalizedStringKey
    let openness: VWOpenness
    /// Whether it can be the same as for all friends.
    let hasDefault: Bool
    var controllerID: String? = nil
    let choose: (VWOpenness) -> Void

    var body: some View {
        let selection = Binding { openness } set: { choose($0) }
        if let controllerID {
            picker(selection).controllerMenuPicker(controllerID, selection: selection,
                choices: (hasDefault ? [VWOpenness.asForAll] : []) + [.nothing, .city, .visits])
        } else {
            picker(selection)
        }
    }

    private func picker(_ selection: Binding<VWOpenness>) -> some View {
        Picker(title, selection: selection) {
            if hasDefault {
                Text("Same as all friends").tag(VWOpenness.asForAll)
            }
            Text("Only that you are here").tag(VWOpenness.nothing)
            Text("Which city you are in").tag(VWOpenness.city)
            Text("The city, and may come to you").tag(VWOpenness.visits)
        }
    }
}
