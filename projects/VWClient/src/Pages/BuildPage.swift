import SwiftUI

extension MenuPage {
    static let build = MenuPage(
        "build", title: "Build", symbol: "hammer.fill", isOnlyInWorld: true
    ) { BuildPage() }
}

/// Puts a simple shape on the ground before the player.
private struct BuildPage: View {
    @Environment(Entrance.self) private var entrance

    var body: some View {
        Group {
            if entrance.engine.isConnected {
                shapes
            } else {
                ContentUnavailableView(
                    LocalizedStringKey(entrance.engine.connectionText), systemImage: "wifi.slash",
                    description: Text("You can build once you are connected."))
            }
        }
    }

    private var shapes: some View {
        Form {
            Section {
                Button("Take back the last change", systemImage: "arrow.uturn.backward") {
                    entrance.engine.building.takeBackLastChange()
                }
            }
            Section {
                ForEach(VWBuildChoice.all, id: \.number) { shape in
                    Button(LocalizedStringKey(shape.name), systemImage: shape.symbol) {
                        entrance.engine.building.place(shape)
                        entrance.closeMenu()
                    }
                }
            } footer: {
                Text("It stands before you, on your own land or where the owner lets you build. Pinch it and hold still to move, turn, size or paint it, or to take it away.")
            }
        }
    }
}
