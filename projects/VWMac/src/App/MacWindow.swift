import SwiftUI

struct MacWindow: View {
    let entrance: Entrance

    var body: some View {
        Group {
            if entrance.stage == .inside {
                ScreenWorld(entrance: entrance)
            } else {
                MacHome(entrance: entrance)
            }
        }
        .frame(minWidth: 640, minHeight: 420)
        .preferredColorScheme(.dark)
        .onReceive(NSWorkspace.shared.notificationCenter.publisher(for: NSWorkspace.willSleepNotification)) { _ in
            entrance.engine.sleep()
        }
        .onReceive(NSWorkspace.shared.notificationCenter.publisher(for: NSWorkspace.didWakeNotification)) { _ in
            entrance.engine.wake()
        }
    }
}
