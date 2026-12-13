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
                    OpenWorldWarning()
                }
                NameField()
                Button { entrance.enter() } label: {
                    Text("Enter").font(.title2).frame(width: 200, height: 36)
                }
                .buttonStyle(.glassProminent)
                .keyboardShortcut(.defaultAction)
                SettingsButton(entrance: entrance).buttonStyle(.glass)
                KeyGuide().padding(.top, 8)
            }
            .padding(32)
        }
        .foregroundStyle(.white)
    }
}
