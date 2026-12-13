import SwiftUI

extension MenuPage {
    static let waypoints = MenuPage("waypoints", title: "Waypoints", symbol: "signpost.right.fill") {
        WaypointsPage()
    }
}

/// Which places have a sign in the world.
private struct WaypointsPage: View {
    // Remembered between launches.
    @AppStorage("ShowWaypoints") private var isOn = true
    @AppStorage("WaypointsToLand") private var toLand = true
    @AppStorage("WaypointsToCities") private var toCities = true
    @AppStorage("WaypointsToGroups") private var toGroups = true
    @AppStorage("WaypointsToFriends") private var toFriends = true
    @AppStorage("WaypointsToStart") private var toStart = true
    @AppStorage("HiddenWaypoints") private var hidden = ""

    var body: some View {
        Form {
            Section {
                Toggle("Show waypoints", isOn: $isOn)
            } footer: {
                Text("Signs in the world show where your places are and how far away. Turn to a sign that stands for several places to see all their names.")
            }
            Section {
                Toggle("My land", systemImage: "house", isOn: $toLand)
                Toggle("My cities", systemImage: "building.2", isOn: $toCities)
                Toggle("Land of my groups", systemImage: "person.3", isOn: $toGroups)
                Toggle("Friends", systemImage: "person", isOn: $toFriends)
                Toggle("Start", systemImage: "flag", isOn: $toStart)
            } footer: {
                Text("The sign of a friend leads to the city they are in, if they let you see it. A place that you mark on the map always has a sign.")
            }
            .disabled(!isOn)
            if !hidden.isEmpty {
                Section {
                    Button("Show hidden signs again", systemImage: "eye") { hidden = "" }
                } footer: {
                    Text("You hid them one by one, in the world.")
                }
            }
        }
    }
}
