import SwiftUI

extension MenuPage {
    static let moving = MenuPage("moving", title: "How to move", symbol: "figure.walk") {
        MovingPage()
    }
}

private struct MovingPage: View {
    @AppStorage("JumpByHopping") private var jumpsByHopping = true
    @AppStorage("JumpBySwinging") private var jumpsBySwinging = true
    @AppStorage("WalkWith") private var walkingHand = "left"
    @AppStorage("SteerByHand") private var steersByHand = false
    @AppStorage("Running") private var canRun = false

    private var walkingHandWords: String {
        ["right": "your right hand", "either": "either hand"][walkingHand, default: "your left hand"]
    }
    private var choosingHandWords: String {
        ["right": "your left hand", "either": "either hand"][walkingHand, default: "your right hand"]
    }

    var body: some View {
        List {
            Section("Walk") {
                row(
                    "Look at a place or a person, pinch with \(walkingHandWords) and keep your fingers together. You walk there until you let go.",
                    symbol: "hand.pinch")
                row(
                    "Turn your head to go another way, or look somewhere else and pinch again. Look at the sky to walk wherever you face.",
                    symbol: "eye")
                if canRun {
                    row("Pinch briefly and then pinch and hold to run.", symbol: "hare")
                }
                if steersByHand {
                    row("Move that hand up to go ahead, down to go back, or sideways.", symbol: "hand.draw")
                }
                if walkingHand != "either" {
                    row(
                        "If you do not walk, the headset cannot tell your hands apart. Allow hand tracking for Nexus Vision World in the headset's Settings, or let either hand walk in the settings here.",
                        symbol: "hand.raised")
                }
                row("Turn your head or your body to turn.", symbol: "arrow.triangle.turn.up.right.diamond")
            }
            Section("Choose") {
                row("Look at a thing and pinch briefly with \(choosingHandWords) to choose it.", symbol: "cursorarrow.click")
                row(
                    "Pinch and hold still to see what you can do with a person or a place\(walkingHand == "either" ? " near you" : "").",
                    symbol: "list.bullet")
            }
            if jumpsByHopping || jumpsBySwinging {
                Section("Jump") {
                    if jumpsByHopping {
                        row("Hop.", symbol: "figure.jumprope")
                    }
                    if jumpsBySwinging {
                        row("Swing both hands up quickly together, without pinching.", symbol: "hands.and.sparkles")
                    }
                    row("Make sure there is clear space around you.", symbol: "exclamationmark.triangle")
                }
            }
            Section("Open and close this menu") {
                row(
                    "Look at the round button at the lower left of your view and pinch briefly. The menu comes out along the bottom. Pinch an item to open its page. The arrow puts the menu away.",
                    symbol: "line.3.horizontal.circle")
            }
            Section("Game controller") {
                row("The left stick walks. Hold the right stick to either side to keep turning. A jumps. Press A again before landing to jump once more. The menu button opens this menu.", symbol: "gamecontroller")
                if canRun {
                    row("Press the left stick down while walking to run.", symbol: "l.joystick.press.down")
                }
            }
            Section("Leave") {
                row("Choose Leave in the menu, or press the Digital Crown.", symbol: "digitalcrown.press")
            }
        }
    }

    private func row(_ text: LocalizedStringKey, symbol: String) -> some View {
        Label {
            Text(text)
        } icon: {
            Image(systemName: symbol)
                .foregroundStyle(.secondary)
        }
        .padding(.vertical, 12)
    }
}
