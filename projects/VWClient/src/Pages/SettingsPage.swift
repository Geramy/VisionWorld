import SwiftUI

extension MenuPage {
    static let settings = MenuPage("settings", title: "Settings", symbol: "gearshape") {
        SettingsPage()
    }
}

private struct SettingsPage: View {
    @Environment(Entrance.self) private var entrance

    // Remembered between launches.
    @AppStorage("WalkWith") private var walkingHand = "left"
    @AppStorage("SteerByHand") private var steersByHand = false
    @AppStorage("WalkingSpeed") private var walkingSpeed = "normal"
    @AppStorage("WalkingGesture") private var gesture = "normal"
    @AppStorage("WalkOnAfterFlick") private var walksOn = false
    @AppStorage("Running") private var canRun = false
    @AppStorage("DarkEdges") private var darkEdges = "normal"
    @AppStorage("JumpByHopping") private var jumpsByHopping = true
    @AppStorage("JumpBySwinging") private var jumpsBySwinging = true
    @AppStorage("PersonalSpace") private var personalSpace = "off"
    @AppStorage("OwnArms") private var showsOwnArms = true
    @AppStorage("ShareHands") private var sharesHands = true
    @AppStorage("ShowMap") private var showsMap = true
    /// One of the names in HudPoints.
    @AppStorage("MapPoint") private var mapPoint = "top_right"
    @AppStorage("ButtonsOnRight") private var hasButtonsOnRight = false
    @AppStorage("ButtonsAtSides") private var hasButtonsAtSides = false
    @AppStorage("HideButtons") private var hidesButtons = true
    @AppStorage("GrownRow") private var hasGrownRow = true
    /// How far out the buttons and the map are; see HudFrame::side.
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
            if VWVoiceTrialButton.isOffered, entrance.stage == .inside {
                Section {
                    Button("Try out voices") {
                        entrance.engine.voiceTrial.press()
                        entrance.closeMenu()
                    }
                } footer: {
                    Text("For one minute a figure stands before you, speaks, and repeats what you say after two seconds. Nothing leaves your \(DeviceWords.name). How loud it was goes into the log, not what was said.")
                }
            }
            Section {
                #if os(visionOS)
                Picker("Walk with", selection: $walkingHand) {
                    Text("Left hand").tag("left")
                    Text("Right hand").tag("right")
                    Text("Either hand").tag("either")
                }
                #endif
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
                Picker("Personal space", selection: $personalSpace) {
                    Text("Off").tag("off")
                    Text("Normal").tag("normal")
                    Text("Large").tag("large")
                }
            } header: {
                Text("Comfort")
            } footer: {
                #if os(visionOS)
                Text("The other hand chooses things. Choose either hand if you use only one, or do not allow hand tracking and cannot walk. Then hold on something far away to walk there, and on something near to see what you can do with it.")
                #endif
                Text("Slow walking and dark edges keep many people from feeling sick. People stay as solid as in a room. If you want more space around you, switch on personal space: whoever comes too close then fades from your sight, and does not notice.")
            }
            #if os(visionOS)
            Section {
                Toggle("Steer by moving the hand", isOn: $steersByHand)
                if steersByHand {
                    Picker("Hand movement for walking", selection: $gesture) {
                        Text("Small").tag("small")
                        Text("Normal").tag("normal")
                        Text("Large").tag("large")
                    }
                    Toggle("Keep walking after a flick", isOn: $walksOn)
                }
            } footer: {
                Text("While you pinch to walk, your hand can also push you ahead, back and sideways.")
            }
            Section {
                Toggle("Jump by hopping", isOn: $jumpsByHopping)
                Toggle("Jump by swinging both hands up", isOn: $jumpsBySwinging)
            } header: {
                Text("Jumping")
            } footer: {
                Text("Counts from the next time you enter the world.")
            }
            Section {
                Toggle("Show my avatar's arms", isOn: $showsOwnArms)
            } footer: {
                Text("You see the body of your avatar when you look down, and its hands where your own are. This needs your permission to track your hands.")
            }
            Section {
                Toggle("Show others my hands", isOn: $sharesHands)
            } footer: {
                Text("People near you see your avatar move its arms, hands and head like you. When this is off, none of that is sent, and they only see where you stand and which way you face.")
            }
            #endif
            Section {
                Toggle("Show the map", isOn: $showsMap)
                #if os(visionOS)
                Picker("Buttons and map", selection: $hasButtonsAtSides) {
                    Text("At the bottom").tag(false)
                    Text("At the sides").tag(true)
                }
                if hasButtonsAtSides {
                    places
                } else {
                    Toggle("Fade the buttons while I do not use them", isOn: $hidesButtons)
                    if VWGrownRow.isOffered {
                        Toggle("Buttons that grow when you look, trial", isOn: $hasGrownRow)
                    }
                }
                Picker("Distance from the middle", selection: $hudSide) {
                    Text("Closest to the middle").tag(27)
                    Text("Closer").tag(30)
                    Text("Normal").tag(33)
                    Text("Farther out").tag(36)
                    Text("Farthest out").tag(39)
                }
                #endif
            }
            Section {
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

    #if os(visionOS)
    @ViewBuilder private var places: some View {
        Picker("Place of the map", selection: $mapPoint) {
            Text("Upper left").tag("top_left")
            Text("Upper right").tag("top_right")
            Text("Lower left").tag("bottom_left")
            Text("Lower right").tag("bottom_right")
        }
        .disabled(!showsMap)
        Toggle("Buttons on the right", isOn: $hasButtonsOnRight)
    }
    #endif
}
