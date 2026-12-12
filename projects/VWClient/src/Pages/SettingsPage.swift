import SwiftUI

extension MenuPage {
    static let settings = MenuPage("settings", title: "Settings", symbol: "gearshape") {
        SettingsPage()
    }
}

private struct SettingsPage: View {
    @Environment(Entrance.self) private var entrance

    // Remembered between launches.
    @AppStorage("WalkWithRightHand") private var walksWithRightHand = false
    @AppStorage("DarkenEdges") private var darkensEdges = true
    @AppStorage("ShowMap") private var showsMap = true

    var body: some View {
        Form {
            if entrance.stage == .inside {
                Section {
                    Button("Set my height") { entrance.engine.setMyHeight() }
                } footer: {
                    Text("Sit or stand the way you want to play, look straight ahead and keep still for a second.")
                }
            }
            Section {
                Toggle("Walk with the right hand", isOn: $walksWithRightHand)
            } footer: {
                Text("The other hand then opens the menu.")
            }
            Section {
                Toggle("Darken the edges while moving", isOn: $darkensEdges)
            } footer: {
                Text("This keeps many people from feeling sick.")
            }
            Section {
                Toggle("Show the map", isOn: $showsMap)
            }
        }
        .onChange(of: walksWithRightHand) {
            entrance.engine.walk(withRightHand: walksWithRightHand)
        }
    }
}
