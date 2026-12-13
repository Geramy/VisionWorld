import SwiftUI

extension MenuPage {
    static let moving = MenuPage("moving", title: "How to move", symbol: "figure.walk") {
        Form {
            Section("Keys and mouse") { KeyGuide() }
            Section("Game controller") { Text("The left stick walks and the right one looks around. A jumps, and the menu button opens this menu.") }
        }
    }
}
