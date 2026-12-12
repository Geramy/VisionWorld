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
    @AppStorage("WalkingSpeed") private var walkingSpeed = "normal"
    @AppStorage("Running") private var canRun = false
    @AppStorage("DarkEdges") private var darkEdges = "normal"
    @AppStorage("ShowMap") private var showsMap = true
    /// One of the names in HudPoints.
    @AppStorage("MapPoint") private var mapPoint = "top_right"
    @AppStorage("ShowClock") private var showsClock = false
    @AppStorage("ShowHud") private var showsHud = true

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
                Picker("Walking speed", selection: $walkingSpeed) {
                    Text("Slow").tag("slow")
                    Text("Normal").tag("normal")
                    Text("Fast").tag("fast")
                }
                Toggle("Running", isOn: $canRun)
                Picker("Darken the edges while moving", selection: $darkEdges) {
                    Text("Off").tag("off")
                    Text("Normal").tag("normal")
                    Text("Strong").tag("strong")
                }
            } header: {
                Text("Comfort")
            } footer: {
                Text("Slow walking and dark edges keep many people from feeling sick.")
            }
            Section {
                Toggle("Show the map", isOn: $showsMap)
                Picker("Place of the map", selection: $mapPoint) {
                    Text("Upper left").tag("top_left")
                    Text("Upper right").tag("top_right")
                    Text("Lower left").tag("bottom_left")
                    Text("Lower right").tag("bottom_right")
                }
                .disabled(!showsMap)
            }
            Section {
                Toggle("Show the time", isOn: $showsClock)
                Toggle("Show things in my view", isOn: $showsHud)
            } footer: {
                Text("When this is off, the map, the time and everything else that comes along with your view is hidden. Warnings are always shown.")
            }
        }
        .onChange(of: walksWithRightHand) {
            entrance.engine.walk(withRightHand: walksWithRightHand)
        }
    }
}
