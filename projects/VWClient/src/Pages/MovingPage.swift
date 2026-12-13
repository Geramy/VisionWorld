import SwiftUI

extension MenuPage {
    static let moving = MenuPage("moving", title: "How to move", symbol: "figure.walk") {
        MovingPage()
    }
}

private struct MovingPage: View {
    @AppStorage("JumpByHopping") private var jumpsByHopping = true
    @AppStorage("JumpBySwinging") private var jumpsBySwinging = true
    @AppStorage("WalkOnAfterFlick") private var walksOn = false
    @AppStorage("Running") private var canRun = false

    var body: some View {
        List {
            Section("Walk") {
                row(
                    "Pinch with either hand and move it up a little, as if you scrolled. You walk where you look. Your arm can rest.",
                    symbol: "hand.pinch")
                row(
                    "Move it further to walk faster, and down to walk backwards. Let go to stop.",
                    symbol: "figure.walk.motion")
                if walksOn {
                    row("Let go while your hand still moves to keep walking. Pinch to stop.", symbol: "hand.draw")
                }
                if canRun {
                    row("Move it much further to run.", symbol: "hare")
                }
                row("Turn your head or your body to turn.", symbol: "arrow.triangle.turn.up.right.diamond")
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
                    "Look at the round button with three lines, at the side of your view, and pinch.",
                    symbol: "line.3.horizontal.circle")
            }
            Section("Game controller") {
                row("The left stick walks and the right one turns. The menu button opens this menu.", symbol: "gamecontroller")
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
