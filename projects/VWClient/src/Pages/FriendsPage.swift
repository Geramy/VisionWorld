import SwiftUI

extension MenuPage {
    static let friends = MenuPage(
        "friends", title: "Friends", symbol: "person.2.fill", isOnlyInWorld: true
    ) { FriendsPage() }
}

private struct FriendsPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var openDetails: Set<VWPersonNumber> = []

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.5)) { time in
            if entrance.engine.isConnected {
                content(of: entrance.engine.friends)
                    .tellProblems(of: entrance.engine, at: time.date)
            } else {
                NotConnectedView(about: "You see your friends here once you are connected.")
            }
        }
    }

    @ViewBuilder
    private func content(of friends: VWFriends) -> some View {
        if friends.isGuest {
            ContentUnavailableView(
                "You are here as a guest", systemImage: "person.crop.circle.badge.questionmark",
                description: Text("This \(DeviceWords.name) could not show who you are. Leave the world and enter it again. If that does not help, restart the \(DeviceWords.name) and unlock it first."))
        } else {
            connected(to: friends)
        }
    }

    private func connected(to friends: VWFriends) -> some View {
        let everyone = friends.everyone
        let asking = everyone.filter { $0.state == .theyAsked }
        let here = everyone.filter { $0.state == .friends }.hereFirst
        let waiting = everyone.filter { $0.state == .youAsked }
        let blocked = friends.blocked
        let rows = asking.flatMap { ["agree-\($0.person)", "no-\($0.person)", "request-block-\($0.person)"] }
            + here.flatMap { FriendRow.controllerRows($0, expanded: openDetails.contains($0.person)) }
            + waiting.map { "take-back-\($0.person)" }
            + ["friends-openness"] + blocked.map { "unblock-\($0.person)" }
        return Form {
            FriendSection(title: "They want to be friends", people: asking) {
                RequestRow(person: $0, friends: friends)
            }
            FriendSection(title: "Friends", people: here) {
                FriendRow(person: $0, friends: friends, isOpen: details(for: $0.person))
            }
            if !everyone.contains(where: { $0.state == .friends }) {
                Section {
                    Text("You have no friends here yet. \(DeviceWords.askAboutSomeone), and choose \u{201C}Ask to be friends\u{201D}.")
                        .foregroundStyle(.secondary)
                }
            }
            FriendSection(title: "You asked", people: waiting) { person in
                LabeledContent(person.name) {
                    let takeBack = { friends.end(person.person) }
                    Button("Take back", action: takeBack)
                        .controllerMenuAction("take-back-\(person.person)", activate: takeBack)
                }
            }
            Section {
                OpennessPicker(
                    title: "Friends may know", openness: friends.openness, hasDefault: false,
                    controllerID: "friends-openness", choose: friends.open(toAll:))
            } footer: {
                Text("Nobody knows where you are unless you choose it here or for one friend.")
            }
            FriendSection(title: "Blocked", people: blocked) { person in
                LabeledContent(person.name.isEmpty ? String(localized: "Someone") : person.name) {
                    let unblock = { friends.unblock(person.person) }
                    Button("Unblock", action: unblock)
                        .controllerMenuAction("unblock-\(person.person)", activate: unblock)
                }
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.friends.id, rows: rows)
        .showsWhenThereIsMore()
    }

    private func details(for person: VWPersonNumber) -> Binding<Bool> {
        Binding { openDetails.contains(person) } set: {
            if $0 { openDetails.insert(person) } else { openDetails.remove(person) }
        }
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
        let agree = { friends.ask(person.person) }
        let decline = { friends.end(person.person) }
        LabeledContent(person.name) {
            // Far enough apart for eyes to tell which one is meant.
            HStack(spacing: 16) {
                Button("Agree", action: agree)
                    .buttonStyle(.borderedProminent)
                    .controllerMenuAction("agree-\(person.person)", activate: agree)
                Button("No", action: decline)
                    .controllerMenuAction("no-\(person.person)", activate: decline)
                Menu("More", systemImage: "ellipsis") {
                    Button("Block", role: .destructive) { isBlocking = true }
                }
                .labelStyle(.iconOnly)
                .controllerMenuAction("request-block-\(person.person)") { isBlocking = true }
            }
            .buttonStyle(.bordered)
            .asksToBlock(person, in: friends, isPresented: $isBlocking)
        }
    }
}

private extension [VWFriend] {
    var hereFirst: [VWFriend] { filter(\.isHere) + filter { !$0.isHere } }
}
