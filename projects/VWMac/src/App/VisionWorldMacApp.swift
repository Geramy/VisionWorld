import SwiftUI

@main
struct VisionWorldMacApp: App {
    @State private var entrance = Entrance()

    var body: some Scene {
        Window("Nexus Vision World", id: "World") {
            MacWindow(entrance: entrance)
        }
        .defaultSize(width: 1280, height: 800)
        .commands {
            CommandMenu("World") {
                Button("Menu") { entrance.toggleMenu() }
                    .keyboardShortcut("m", modifiers: [.command, .shift])
                Button("Friends") { entrance.pressMenu("friends") }
                    .keyboardShortcut("f", modifiers: [.command, .shift])
                Divider()
                Button("Leave the World") { entrance.leave() }
                    .disabled(entrance.stage == .outside)
            }
        }
    }
}
