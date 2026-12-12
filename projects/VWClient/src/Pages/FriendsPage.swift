import SwiftUI

extension MenuPage {
    static let friends = MenuPage(
        "friends", title: "Friends", symbol: "person.2.fill", isOnlyInWorld: true
    ) { FriendsPage() }
}

private struct FriendsPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var problem: String?

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.5)) { time in
            if entrance.engine.isConnected {
                content(of: entrance.engine.friends)
                    .onChange(of: time.date) {
                        problem = entrance.engine.friends.takeProblem() ?? problem
                    }
            } else {
                ContentUnavailableView(
                    LocalizedStringKey(entrance.engine.connectionText), systemImage: "wifi.slash",
                    description: Text("You see your friends here once you are connected."))
            }
        }
        .alert(
            "Friends", isPresented: Binding { problem != nil } set: { _ in problem = nil }
        ) {
            Button("OK") { problem = nil }
        } message: {
            Text(LocalizedStringKey(problem ?? ""))
        }
    }

    @ViewBuilder
    private func content(of friends: VWFriends) -> some View {
        if friends.isGuest {
            ContentUnavailableView(
                "You are here as a guest", systemImage: "person.crop.circle.badge.questionmark",
                description: Text("This headset could not show who you are. Leave the world and enter it again. If that does not help, restart the headset and unlock it first."))
        } else {
            connected(to: friends)
        }
    }

    private func connected(to friends: VWFriends) -> some View {
        let everyone = friends.everyone
        return Form {
            FriendSection(title: "They want to be friends", people: everyone.filter { $0.state == .theyAsked }) {
                RequestRow(person: $0, friends: friends)
            }
            FriendSection(title: "Friends", people: everyone.filter { $0.state == .friends }.hereFirst) {
                FriendRow(person: $0, friends: friends)
            }
            if !everyone.contains(where: { $0.state == .friends }) {
                Section {
                    Text("You have no friends here yet. Look at someone, pinch and hold still, and choose \u{201C}Ask to be friends\u{201D}.")
                        .foregroundStyle(.secondary)
                }
            }
            FriendSection(title: "You asked", people: everyone.filter { $0.state == .youAsked }) { person in
                LabeledContent(person.name) {
                    Button("Take back") { friends.end(person.person) }
                }
            }
            Section {
                OpennessPicker(
                    title: "Friends may know", openness: friends.openness, hasDefault: false,
                    choose: friends.open(toAll:))
            } footer: {
                Text("Nobody knows where you are unless you choose it here or for one friend.")
            }
            FriendSection(title: "Blocked", people: friends.blocked) { person in
                LabeledContent(person.name.isEmpty ? String(localized: "Someone") : person.name) {
                    Button("Unblock") { friends.unblock(person.person) }
                }
            }
        }
        .showsWhenThereIsMore()
    }
}

/// Nothing at all when there is nobody in it.
private struct FriendSection<Row: View>: View {
    let title: LocalizedStringKey
    let people: [VWFriend]
    @ViewBuilder let row: (VWFriend) -> Row

    var body: some View {
        if !people.isEmpty {
            Section(title) {
                ForEach(people, id: \.person) { row($0) }
            }
        }
    }
}

private struct RequestRow: View {
    let person: VWFriend
    let friends: VWFriends

    @State private var isBlocking = false

    var body: some View {
        LabeledContent(person.name) {
            // Far enough apart for eyes to tell which one is meant.
            HStack(spacing: 16) {
                Button("Agree") { friends.ask(person.person) }
                    .buttonStyle(.borderedProminent)
                Button("No") { friends.end(person.person) }
                Menu("More", systemImage: "ellipsis") {
                    Button("Block", role: .destructive) { isBlocking = true }
                }
                .labelStyle(.iconOnly)
            }
            .buttonStyle(.bordered)
            .asksToBlock(person, in: friends, isPresented: $isBlocking)
        }
    }
}

private extension [VWFriend] {
    var hereFirst: [VWFriend] { filter(\.isHere) + filter { !$0.isHere } }
}
