import SwiftUI

extension MenuPage {
    static let rights = MenuPage(
        "rights", title: "Who may come here", symbol: "person.badge.key.fill",
        isOnlyInWorld: true, isListed: false
    ) { RightsPage() }
}

/// Who may come to the land that the player chose in the world, and who decides that.
private struct RightsPage: View {
    @Environment(Entrance.self) private var entrance

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.5)) { time in
            let rights = entrance.engine.rights
            if !entrance.engine.isConnected {
                NotConnectedView(about: "You see who may come to your land here once you are connected.")
            } else if rights.isKnown {
                RightsForm(rights: rights)
                    .tellProblems(at: time.date, take: rights.takeProblem)
            } else {
                ProgressView()
                    .tellProblems(at: time.date, take: rights.takeProblem)
            }
        }
    }
}

private struct RightsForm: View {
    let rights: VWRights

    var body: some View {
        Form {
            Section {
                Picker("Who may come here", selection: Binding { rights.visitors } set: { rights.letIn($0) }) {
                    Text("Everyone").tag(VWVisitors.everyone)
                    if !rights.isOfGroup {
                        Text(rights.isOwn ? "Only my friends" : "Only friends of the owner")
                            .tag(VWVisitors.friends)
                    }
                    Text("Nobody else").tag(VWVisitors.nobody)
                }
            } header: {
                // Someone named the city, so it must not be read as markup.
                Text(verbatim: rights.city)
            } footer: {
                Text("This is for the piece of land that you pointed at. Its owner may always come.")
            }
            Section {
                ForEach(rights.holders, id: \.key) { HolderRow(holder: $0, rights: rights) }
                CandidateMenu(rights: rights)
            } header: {
                Text("People with a right of their own")
            } footer: {
                Text("They may come even if others may not. Whoever may decide can also open and close the land, and let others in.")
            }
        }
        .showsWhenThereIsMore()
    }
}

private struct HolderRow: View {
    let holder: VWRightHolder
    let rights: VWRights

    @State private var isOpen = false

    var body: some View {
        DisclosureGroup(isExpanded: $isOpen) {
            toggle("May come here", .come)
            toggle("May build here", .build)
            toggle("May move things that others put here", .moveThings)
            toggle("May decide who comes", .decide)
            Button("Take all rights away", role: .destructive) { rights.remove(holder) }
        } label: {
            HolderLabel(holder: holder)
        }
    }

    private func toggle(_ title: LocalizedStringKey, _ right: VWLandRight) -> some View {
        Toggle(title, isOn: Binding { holder.has(right) } set: { rights.change(holder, right, to: $0) })
    }
}

private struct HolderLabel: View {
    let holder: VWRightHolder

    var body: some View {
        Label {
            if holder.name.isEmpty {
                Text("Someone")
            } else {
                Text(verbatim: holder.name)
            }
        } icon: {
            Image(systemName: holder.isGroup ? "person.3.fill" : "person.fill")
        }
    }
}

private struct CandidateMenu: View {
    let rights: VWRights

    var body: some View {
        let candidates = rights.candidates
        if candidates.isEmpty {
            Text("Friends and groups that you can let in appear here.")
                .foregroundStyle(.secondary)
        } else {
            Menu("Let someone in", systemImage: "person.fill.badge.plus") {
                ForEach(candidates, id: \.key) { candidate in
                    Button {
                        rights.change(candidate, .come, to: true)
                    } label: {
                        HolderLabel(holder: candidate)
                    }
                }
            }
        }
    }
}
