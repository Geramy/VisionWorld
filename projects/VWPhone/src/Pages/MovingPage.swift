import SwiftUI

extension MenuPage {
    static let moving = MenuPage("moving", title: "How to move", symbol: "figure.walk") {
        Form {
            Section("Walk") {
                Label("Put your left thumb on the left half and push it where you want to go. Push further to run.", systemImage: "hand.draw")
                Label("Drag on the right half to look around.", systemImage: "arrow.left.and.right")
                Label("Touch the arrow at the right to jump.", systemImage: "arrow.up.circle")
            }
            Section("People and places") {
                Label("Hold a finger on somebody or somewhere to see what you can do there.", systemImage: "hand.tap")
            }
            Section("Keyboard and game controller") {
                Label("W A S D walk, Shift runs and Space jumps.", systemImage: "keyboard")
                Label("Push the left stick to move. Click it to switch between running and walking. The right stick looks around. A jumps. Press A again before landing to jump once more.", systemImage: "gamecontroller")
            }
        }
    }
}
