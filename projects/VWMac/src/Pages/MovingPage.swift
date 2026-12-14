import SwiftUI

extension MenuPage {
    static let moving = MenuPage("moving", title: "How to move", symbol: "figure.walk") {
        Form {
            Section("Keys and mouse") { KeyGuide() }
            Section("Game controller") { Text("Push the left stick to move. Click it to switch between running and walking. The right stick looks around. A jumps, and the menu button opens this menu.") }
        }
    }
}
