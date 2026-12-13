import SwiftUI

/// Where the settings page begins to remove everything about the player.
struct RemoveDataSection: View {
    @Environment(Entrance.self) private var entrance
    @State private var isOpen = false

    var body: some View {
        // The connection comes and goes while the page is open.
        TimelineView(.periodic(from: .now, by: 1)) { _ in
            let canAsk = entrance.engine.isConnected && !entrance.engine.friends.isGuest
            Section {
                Button("Remove my data", role: .destructive) { isOpen = true }
                    .disabled(!canAsk)
            } footer: {
                Text(canAsk
                    ? "Removes you from the world, with all that it knows about you."
                    : "You can remove all that the world knows about you while you are in the world and connected to others.")
            }
        }
        .sheet(isPresented: $isOpen) { RemoveDataView() }
    }
}
