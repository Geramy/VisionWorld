import SwiftUI

extension MenuPage {
    static let settings = MenuPage("settings", title: "Settings", symbol: "gearshape") {
        SettingsPage()
    }
}

private struct SettingsPage: View {
    @Environment(Entrance.self) private var entrance

    // Remembered between launches.
    @AppStorage("WalkingSpeed") private var walkingSpeed = "normal"
    @AppStorage("WalkingGesture") private var gesture = "normal"
    @AppStorage("WalkOnAfterFlick") private var walksOn = false
    @AppStorage("Running") private var canRun = false
    @AppStorage("DarkEdges") private var darkEdges = "normal"
    @AppStorage("JumpByHopping") private var jumpsByHopping = true
    @AppStorage("JumpBySwinging") private var jumpsBySwinging = true
    @AppStorage("PersonalSpace") private var personalSpace = "normal"
    @AppStorage("ShowMap") private var showsMap = true
    /// One of the names in HudPoints.
    @AppStorage("MapPoint") private var mapPoint = "top_right"
    @AppStorage("ButtonsOnRight") private var hasButtonsOnRight = false
    /// Where the things at the sides end, in degrees from the middle; see HudFrame.
    @AppStorage("HudSide") private var hudSide = 33
    @AppStorage("ShowClock") private var showsClock = false
    @AppStorage("ShowHud") private var showsHud = true

    var body: some View {
        Form {
            #if os(visionOS)
            if entrance.stage == .inside {
                Section {
                    Button("Set my height") { entrance.engine.setMyHeight() }
                } footer: {
                    Text("Sit or stand the way you want to play, look straight ahead and keep still for a second.")
                }
            }
            #endif
            Section {
                Picker("Walking speed", selection: $walkingSpeed) {
                    Text("Slow").tag("slow")
                    Text("Normal").tag("normal")
                    Text("Fast").tag("fast")
                }
                #if os(visionOS)
                Picker("Hand movement for walking", selection: $gesture) {
                    Text("Small").tag("small")
                    Text("Normal").tag("normal")
                    Text("Large").tag("large")
                }
                Toggle("Keep walking after a flick", isOn: $walksOn)
                #endif
                Toggle("Running", isOn: $canRun)
                Picker("Darken the edges while moving", selection: $darkEdges) {
                    Text("Off").tag("off")
                    Text("Normal").tag("normal")
                    Text("Strong").tag("strong")
                }
                Picker("Personal space", selection: $personalSpace) {
                    Text("Off").tag("off")
                    Text("Normal").tag("normal")
                    Text("Large").tag("large")
                }
            } header: {
                Text("Comfort")
            } footer: {
                Text("Slow walking and dark edges keep many people from feeling sick. People who come into your personal space fade from your sight; they do not notice.")
            }
            #if os(visionOS)
            Section {
                Toggle("Jump by hopping", isOn: $jumpsByHopping)
                Toggle("Jump by swinging both hands up", isOn: $jumpsBySwinging)
            } header: {
                Text("Jumping")
            } footer: {
                Text("Counts from the next time you enter the world.")
            }
            #endif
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
                Toggle("Buttons on the right", isOn: $hasButtonsOnRight)
                Picker("Map and buttons", selection: $hudSide) {
                    Text("Closest to the middle").tag(27)
                    Text("Closer").tag(30)
                    Text("Normal").tag(33)
                    Text("Farther out").tag(36)
                    Text("Farthest out").tag(39)
                }
                Toggle("Show the time", isOn: $showsClock)
                Toggle("Show things in my view", isOn: $showsHud)
            } footer: {
                Text("When this is off, the map, the time and everything else that comes along with your view is hidden. Warnings and the first button are always shown.")
            }
            if VWTestServerField.isOffered, entrance.stage == .outside {
                TestServerSection()
            }
        }
        .onChange(of: hasButtonsOnRight) {
            // The map takes the side that the buttons leave.
            let height = mapPoint.hasPrefix("top") ? "top" : "bottom"
            mapPoint = height + (hasButtonsOnRight ? "_left" : "_right")
        }
    }
}
