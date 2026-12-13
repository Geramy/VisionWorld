import SwiftUI

struct MacWindow: View {
    let entrance: Entrance

    var body: some View {
        Group {
            if entrance.stage == .inside {
                ScreenWorld(entrance: entrance)
            } else if entrance.welcome.isOpen {
                ScreenWelcome(entrance: entrance) { entrance.enter() }
            } else {
                MacHome(entrance: entrance)
            }
        }
        .frame(minWidth: 640, minHeight: 420)
        .preferredColorScheme(.dark)
        .onOpenURL { entrance.engine.importing.open($0) }
    }
}
