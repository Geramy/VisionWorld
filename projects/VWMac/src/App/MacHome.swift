import SwiftUI

/// What the window shows outside the world.
struct MacHome: View {
    let entrance: Entrance

    var body: some View {
        ZStack {
            Backdrop()
            VStack(spacing: 28) {
                VStack(spacing: 8) {
                    Text("Nexus Vision World").font(.system(size: 56, weight: .bold))
                    Text(entrance.farewell ?? entrance.server.welcome).font(.title3)
                }
                WaitingFile(importing: entrance.engine.importing)
                VStack(spacing: 16) {
                    NameField()
                    Button("Enter") { entrance.enter() }
                        .buttonStyle(.homeMain)
                        .keyboardShortcut(.defaultAction)
                    HStack(spacing: 12) {
                        AvatarButton(entrance: entrance)
                        SettingsButton(entrance: entrance)
                    }
                    .buttonStyle(.homeSide)
                }
                .frame(maxWidth: 400)
                KeyGuide().padding(.top, 8)
            }
            .padding(32)
        }
        .foregroundStyle(.white)
    }
}
