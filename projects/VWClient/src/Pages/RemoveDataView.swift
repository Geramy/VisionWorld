import SwiftUI

/// Says what goes and what stays before the player is removed, and asks twice.
struct RemoveDataView: View {
    @Environment(Entrance.self) private var entrance
    @Environment(\.dismiss) private var dismiss
    @State private var heir: VWPersonNumber = 0
    @State private var isAsking = false
    @State private var isWaiting = false
    @State private var problem: String?

    var body: some View {
        NavigationStack {
            Form {
                Section {
                    Text("Your name, your look and your key, here and in the world")
                    Text("Your friends, groups and the people you blocked")
                    Text("Your inventory, and gifts from you that nobody has taken yet")
                    Text("Messages from you or to you that nobody has read yet")
                    Text("What you reported")
                    Text("What you built, also on the land of others")
                } header: {
                    Text("This goes at once, for good")
                }
                Section("This stays") {
                    Text("What friends already took as a gift from you, without your name")
                    Text("A list of who claimed or gave away which land when. It has a number instead of your name.")
                    Text("What others reported about you, until someone has dealt with it, at most 90 days")
                    Text("Encrypted copies of the world, in case the server fails. The last one with you in it is deleted after 14 days.")
                    if VWFriends.leavesDevice {
                        Text("The entry of this \(DeviceWords.name) in the Nexus network, which carries the world: its keys and last network address, without your name. The app cannot remove it yet.")
                    }
                }
                Section {
                    Picker("Your land", selection: $heir) {
                        Text("Nobody gets it").tag(VWPersonNumber(0))
                        ForEach(friends, id: \.person) { Text(verbatim: $0.name).tag($0.person) }
                    }
                } footer: {
                    Text("Choose a friend who gets your land. Otherwise others can claim it.")
                }
                if let problem {
                    Label(LocalizedStringKey(problem), systemImage: "exclamationmark.circle")
                        .foregroundStyle(.orange)
                }
            }
            .formStyle(.grouped)
            .navigationTitle("Remove my data")
            .fitsASheet()
            .toolbar {
                ToolbarItem(placement: .cancellationAction) { Button("Cancel") { dismiss() } }
                ToolbarItem(placement: .confirmationAction) {
                    Button("Remove", role: .destructive) { isAsking = true }
                        .disabled(isWaiting)
                }
            }
            .confirmationDialog(
                "Remove everything about you?", isPresented: $isAsking, titleVisibility: .visible
            ) {
                Button("Remove everything", role: .destructive, action: remove)
                Button("Cancel", role: .cancel) {}
            } message: {
                Text("Nobody can bring it back. You leave the world, and can come again as someone new.")
            }
            .task(id: isWaiting) { await waitForAnswer() }
        }
    }

    private var friends: [VWFriend] {
        entrance.engine.friends.everyone.filter { $0.state == .friends }
    }

    private func remove() {
        problem = nil
        entrance.engine.friends.removeMe(givingLandTo: heir)
        isWaiting = true
    }

    /// When all went well, the entrance closes the world and this page with it.
    private func waitForAnswer() async {
        for _ in 0..<60 where isWaiting && problem == nil {
            try? await Task.sleep(for: .milliseconds(250))
            problem = entrance.engine.friends.takeProblem()
        }
        while entrance.engine.friends.isBeingRemoved, !Task.isCancelled {
            try? await Task.sleep(for: .milliseconds(250))
        }
        if isWaiting, !Task.isCancelled, !entrance.engine.friends.isRemoved {
            problem = problem ?? "The world did not answer. Please try again later."
            isWaiting = false
        }
    }
}
