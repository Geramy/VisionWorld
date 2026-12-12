import SwiftUI

extension MenuPage {
    static let moving = MenuPage("moving", title: "How to move", symbol: "figure.walk") {
        MovingPage()
    }
}

private struct MovingPage: View {
    @AppStorage("WalkWithRightHand") private var walksWithRightHand = false

    var body: some View {
        List {
            Section("Walk") {
                row(
                    walksWithRightHand
                        ? "Pinch with your right hand and push it forward. You walk where you look."
                        : "Pinch with your left hand and push it forward. You walk where you look.",
                    symbol: "hand.pinch")
                row("Push further to run. Pull back to walk backwards.", symbol: "hare")
                row("Turn your head or your body to turn.", symbol: "arrow.triangle.turn.up.right.diamond")
            }
            Section("Open and close this menu") {
                row(
                    walksWithRightHand
                        ? "Pinch with your left hand and hold it still until the ring is full."
                        : "Pinch with your right hand and hold it still until the ring is full.",
                    symbol: "circle.dashed")
            }
            Section("Game controller") {
                row("The left stick walks and the right one turns. The menu button opens this menu.", symbol: "gamecontroller")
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
