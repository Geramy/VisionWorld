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
                Button("Take back the last change", systemImage: "arrow.uturn.backward", action: undo)
                    .controllerMenuAction("undo", activate: undo)
            }
            Section {
                ForEach(VWBuildChoice.all, id: \.number) { shape in
                    let place = {
                        entrance.engine.building.place(shape)
                        entrance.closeMenu()
                    }
                    Button(LocalizedStringKey(shape.name), systemImage: shape.symbol, action: place)
                        .controllerMenuAction("shape-\(shape.number)", activate: place)
                }
            } footer: {
                Text("It stands before you, on your own land or where the owner lets you build. Pinch it and hold still to move, turn, size or paint it, or to take it away.")
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.build.id,
                                  rows: ["undo"] + VWBuildChoice.all.map { "shape-\($0.number)" })
    }

    private func undo() { entrance.engine.building.takeBackLastChange() }
}
