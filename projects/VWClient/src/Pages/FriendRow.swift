import SwiftUI

/// A friend, where they are, and what they may know of the player.
struct FriendRow: View {
    let person: VWFriend
    let friends: VWFriends

    @Environment(Entrance.self) private var entrance
    @State private var isOpen = false
    @State private var isBlocking = false

    var body: some View {
        DisclosureGroup(isExpanded: $isOpen) {
            OpennessPicker(
                title: "They may know", openness: person.openness, hasDefault: true
            ) { friends.open($0, to: person.person) }
            HStack(spacing: 16) {
                Button("Remove friend", role: .destructive) { friends.end(person.person) }
                Button("Block", role: .destructive) { isBlocking = true }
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
                Button("Write") {
                    entrance.menu.conversation = VWAudience(kind: .friend, number: person.person)
                    entrance.openMenu("chat")
                }
                if person.canBeVisited {
                    Button("Go to") { friends.go(to: person.person) }
                }
            }
        }
    }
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
    let choose: (VWOpenness) -> Void

    var body: some View {
        Picker(title, selection: Binding { openness } set: { choose($0) }) {
            if hasDefault {
                Text("Same as all friends").tag(VWOpenness.asForAll)
            }
            Text("Only that you are here").tag(VWOpenness.nothing)
            Text("Which city you are in").tag(VWOpenness.city)
            Text("The city, and may come to you").tag(VWOpenness.visits)
        }
    }
}
