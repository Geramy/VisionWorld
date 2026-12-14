import SwiftUI

extension MenuPage {
    static let waypoints = MenuPage("waypoints", title: "Waypoints", symbol: "signpost.right.fill") {
        WaypointsPage()
    }
}

/// Which places have a sign in the world.
private struct WaypointsPage: View {
    @Environment(Entrance.self) private var entrance
    // Remembered between launches.
    @AppStorage("ShowWaypoints") private var isOn = true
    @AppStorage("WaypointsToLand") private var toLand = true
    @AppStorage("WaypointsToCities") private var toCities = true
    @AppStorage("WaypointsToGroups") private var toGroups = true
    @AppStorage("WaypointsToFriends") private var toFriends = true
    @AppStorage("WaypointsToStart") private var toStart = true
    @AppStorage("HiddenWaypoints") private var hidden = ""

    private var rows: [String] {
        ["waypoints"] + (isOn ? ["land", "cities", "groups", "friends", "start"] : [])
            + (hidden.isEmpty ? [] : ["hidden"])
    }

    var body: some View {
        Form {
            Section {
                Toggle("Show waypoints", isOn: $isOn)
                    .controllerMenuToggle("waypoints", value: $isOn)
            } footer: {
                Text("Signs in the world show where your places are and how far away. Turn to a sign that stands for several places to see all their names.")
            }
            Section {
                Toggle("My land", systemImage: "house", isOn: $toLand)
                    .controllerMenuToggle("land", value: $toLand)
                Toggle("My cities", systemImage: "building.2", isOn: $toCities)
                    .controllerMenuToggle("cities", value: $toCities)
                Toggle("Land of my groups", systemImage: "person.3", isOn: $toGroups)
                    .controllerMenuToggle("groups", value: $toGroups)
                Toggle("Friends", systemImage: "person", isOn: $toFriends)
                    .controllerMenuToggle("friends", value: $toFriends)
                Toggle("Start", systemImage: "flag", isOn: $toStart)
                    .controllerMenuToggle("start", value: $toStart)
            } footer: {
                Text("The sign of a friend leads to the city they are in, if they let you see it. A place that you mark on the map always has a sign.")
            }
            .disabled(!isOn)
            if !hidden.isEmpty {
                Section {
                    Button("Show hidden signs again", systemImage: "eye", action: showHidden)
                        .controllerMenuAction("hidden", activate: showHidden)
                } footer: {
                    Text("You hid them one by one, in the world.")
                }
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.waypoints.id, rows: rows)
    }

    private func showHidden() { hidden = "" }
}
