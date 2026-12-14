import SwiftUI

extension MenuPage {
    static let settings = MenuPage("settings", title: "Settings", symbol: "gearshape") {
        SettingsPage()
    }
}

private struct SettingsPage: View {
    @Environment(Entrance.self) private var entrance
    @Environment(\.dismiss) private var dismiss

    // Remembered between launches.
    @AppStorage("WalkWith") private var walkingHand = "left"
    @AppStorage("SteerByHand") private var steersByHand = false
    @AppStorage("WalkingSpeed") private var walkingSpeed = "normal"
    @AppStorage("WalkingGesture") private var gesture = "normal"
    @AppStorage("WalkOnAfterFlick") private var walksOn = false
    @AppStorage("Running") private var canRun = false
    #if !os(visionOS)
    @AppStorage("ControllerMoveSpeed") private var controllerMoveSpeed = "normal"
    @AppStorage("ControllerLookSpeed") private var controllerLookSpeed = "normal"
    #endif
    @AppStorage("DarkEdges") private var darkEdges = "normal"
    @AppStorage("JumpByHopping") private var jumpsByHopping = true
    @AppStorage("JumpBySwinging") private var jumpsBySwinging = true
    @AppStorage("PersonalSpace") private var personalSpace = "off"
    @AppStorage("OwnArms") private var showsOwnArms = true
    @AppStorage("ShareHands") private var sharesHands = true
    @AppStorage("ShowMap") private var showsMap = true
    @AppStorage("ShowClock") private var showsClock = false
    @AppStorage("ShowHud") private var showsHud = true

    private static let speeds = ["slow", "normal", "fast"]

    private var controllerRows: [String] {
        var rows = [String]()
        #if os(visionOS)
        rows += ["height"]
        #endif
        if VWVoiceButtons.offersTrial { rows += ["try-voices"] }
        #if os(visionOS)
        rows += ["walking-hand"]
        #endif
        rows += ["walking-speed", "running", "dark-edges", "personal-space"]
        #if os(visionOS)
        rows += ["steer-by-hand"]
        if steersByHand { rows += ["gesture", "walk-on"] }
        rows += ["jump-by-hopping", "jump-by-swinging", "own-arms", "share-hands"]
        #else
        rows += ["controller-move", "controller-look", "show-map"]
        #endif
        return rows + [MenuPage.graphics.id, "show-clock", "show-hud", "first-steps"]
    }

    var body: some View {
        Form {
            Section {
                NavigationLink(value: MenuPage.intelligence.id) {
                    MenuRow(title: MenuPage.intelligence.title, symbol: MenuPage.intelligence.symbol)
                }
            }
            #if os(visionOS)
            if entrance.stage == .inside {
                Section {
                    Button("Set my height", action: setHeight)
                        .controllerMenuAction("height", activate: setHeight)
                } footer: {
                    Text("Sit or stand the way you want to play, look straight ahead and keep still for a second.")
                }
            }
            #endif
            if VWVoiceButtons.offersTrial, entrance.stage == .inside {
                Section {
                    Button("Try out voices", action: tryVoices)
                        .controllerMenuAction("try-voices", activate: tryVoices)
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
                .controllerMenuPicker("walking-hand", selection: $walkingHand, choices: ["left", "right", "either"])
                #endif
                Picker("Walking speed", selection: $walkingSpeed) {
                    Text("Slow").tag("slow")
                    Text("Normal").tag("normal")
                    Text("Fast").tag("fast")
                }
                .controllerMenuPicker("walking-speed", selection: $walkingSpeed, choices: Self.speeds)
                Toggle("Running", isOn: $canRun)
                    .controllerMenuToggle("running", value: $canRun)
                Picker("Darken the edges while moving", selection: $darkEdges) {
                    Text("Off").tag("off")
                    Text("Normal").tag("normal")
                    Text("Strong").tag("strong")
                }
                .controllerMenuPicker("dark-edges", selection: $darkEdges, choices: ["off", "normal", "strong"])
                Picker("Personal space", selection: $personalSpace) {
                    Text("Off").tag("off")
                    Text("Normal").tag("normal")
                    Text("Large").tag("large")
                }
                .controllerMenuPicker("personal-space", selection: $personalSpace, choices: ["off", "normal", "large"])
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
                    .controllerMenuToggle("steer-by-hand", value: $steersByHand)
                if steersByHand {
                    Picker("Hand movement for walking", selection: $gesture) {
                        Text("Small").tag("small")
                        Text("Normal").tag("normal")
                        Text("Large").tag("large")
                    }
                    .controllerMenuPicker("gesture", selection: $gesture, choices: ["small", "normal", "large"])
                    Toggle("Keep walking after a flick", isOn: $walksOn)
                        .controllerMenuToggle("walk-on", value: $walksOn)
                }
            } footer: {
                Text("While you pinch to walk, your hand can also push you ahead, back and sideways.")
            }
            Section {
                Toggle("Jump by hopping", isOn: $jumpsByHopping)
                    .controllerMenuToggle("jump-by-hopping", value: $jumpsByHopping)
                Toggle("Jump by swinging both hands up", isOn: $jumpsBySwinging)
                    .controllerMenuToggle("jump-by-swinging", value: $jumpsBySwinging)
            } header: {
                Text("Jumping")
            } footer: {
                Text("Counts from the next time you enter the world.")
            }
            Section {
                Toggle("Show my avatar's arms", isOn: $showsOwnArms)
                    .controllerMenuToggle("own-arms", value: $showsOwnArms)
            } footer: {
                Text("You see the body of your avatar when you look down, and its hands where your own are. This needs your permission to track your hands.")
            }
            Section {
                Toggle("Show others my hands", isOn: $sharesHands)
                    .controllerMenuToggle("share-hands", value: $sharesHands)
            } footer: {
                Text("People near you see your avatar move its arms, hands and head like you. When this is off, none of that is sent, and they only see where you stand and which way you face.")
            }
            #endif
            #if !os(visionOS)
            Section("Game controller") {
                controllerSpeed("Movement speed", selection: $controllerMoveSpeed)
                    .controllerMenuPicker("controller-move", selection: $controllerMoveSpeed, choices: Self.speeds)
                controllerSpeed("Look speed", selection: $controllerLookSpeed)
                    .controllerMenuPicker("controller-look", selection: $controllerLookSpeed, choices: Self.speeds)
            }
            Section {
                Toggle("Show the map", isOn: $showsMap)
                    .controllerMenuToggle("show-map", value: $showsMap)
            }
            #endif
            Section {
                NavigationLink(value: MenuPage.graphics.id) {
                    MenuRow(title: MenuPage.graphics.title, symbol: MenuPage.graphics.symbol)
                }
                .controllerMenuAction(MenuPage.graphics.id) { entrance.menu.pages.append(MenuPage.graphics.id) }
            } footer: {
                Text("How finely people, the land, the sky and everything else are drawn.")
            }
            Section {
                Toggle("Show the time", isOn: $showsClock)
                    .controllerMenuToggle("show-clock", value: $showsClock)
                Toggle("Show things in my view", isOn: $showsHud)
                    .controllerMenuToggle("show-hud", value: $showsHud)
            } footer: {
                Text("When this is off, the map, the time and everything else that comes along with your view is hidden. Warnings and the first button are always shown.")
            }
            Section {
                if entrance.stage == .inside {
                    Button("Show me the first steps again", action: firstSteps)
                        .controllerMenuAction("first-steps", activate: firstSteps)
                } else {
                    Button("Show the welcome again") {
                        #if os(visionOS)
                        entrance.menu.pages = []
                        #else
                        dismiss()
                        #endif
                        entrance.welcome.open()
                    }
                }
            }
            RudeWordsSection()
            RemoveDataSection()
            if VWTestServerField.isOffered, entrance.stage == .outside {
                TestServerSection()
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.settings.id, rows: controllerRows)
    }

    private func tryVoices() {
        entrance.engine.voice.pressTrial()
        entrance.closeMenu()
    }

    private func firstSteps() {
        entrance.engine.firstSteps.begin()
        entrance.closeMenu()
    }

    #if os(visionOS)
    private func setHeight() { entrance.engine.setMyHeight() }
    #endif

    #if !os(visionOS)
    private func controllerSpeed(_ title: LocalizedStringKey, selection: Binding<String>) -> some View {
        Picker(title, selection: selection) {
            Text("Slow").tag("slow")
            Text("Normal").tag("normal")
            Text("Fast").tag("fast")
        }
    }
    #endif
}
