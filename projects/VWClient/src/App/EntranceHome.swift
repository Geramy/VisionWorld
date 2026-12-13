import SwiftUI

/// What the window shows outside the world.
struct EntranceHome: View {
    let entrance: Entrance
    /// Whether this is the window that the player used last.
    let isInUse: Bool

    @Environment(\.openImmersiveSpace) private var openImmersiveSpace
    @Environment(\.scenePhase) private var scenePhase

    private var shouldEnter: Bool { entrance.entersByItself && scenePhase == .active && isInUse }

    var body: some View {
        if entrance.welcome.isOpen {
            Welcome(enter: enter)
        } else {
            home
        }
    }

    private var home: some View {
        ScrollView {
            VStack(spacing: 32) {
                VStack(spacing: 12) {
                    Text("Nexus Vision World")
                        .font(.extraLargeTitle)
                        .accessibilityAddTraits(.isHeader)
                    Text(entrance.problem ?? entrance.farewell ?? entrance.server.welcome)
                        .foregroundStyle(.secondary)
                }
                WaitingFile(importing: entrance.engine.importing)
                NameField()
                    .frame(maxWidth: 360)
                    .disabled(entrance.stage != .outside)
                Button(action: enter) {
                    Text("Enter")
                        .font(.title2)
                        .frame(minWidth: 200, minHeight: 60)
                }
                .disabled(entrance.stage != .outside)
                VStack(spacing: 12) {
                    Button { entrance.welcome.open(at: .look) } label: {
                        MenuRow(title: MenuPage.avatar.title, symbol: MenuPage.avatar.symbol)
                    }
                    .buttonBorderShape(.roundedRectangle)
                    .disabled(entrance.stage != .outside)
                    ForEach(MenuPages.atTheEntrance) { page in
                        NavigationLink(value: page.id) {
                            MenuRow(title: page.title, symbol: page.symbol)
                        }
                        .buttonBorderShape(.roundedRectangle)
                    }
                }
            }
            .multilineTextAlignment(.center)
            .padding(48)
        }
        .scrollBounceBehavior(.basedOnSize)
        .frame(maxHeight: .infinity)
        // The system refuses to open the world while nobody looks, so wait for that
        // and try again until it works.
        .task(id: shouldEnter) {
            while shouldEnter, !Task.isCancelled {
                await entrance.enter(openImmersiveSpace)
                try? await Task.sleep(for: .seconds(2))
            }
        }
    }

    private func enter() {
        Task { await entrance.enter(openImmersiveSpace) }
    }
}
