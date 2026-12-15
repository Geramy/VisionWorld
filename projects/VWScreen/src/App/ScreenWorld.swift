#if os(iOS)
import GameController
#endif
import SwiftUI

/// The world over the whole window, with the menu beside it while that is open.
struct ScreenWorld: View {
    let entrance: Entrance

    var body: some View {
        ZStack(alignment: .trailing) {
            WorldSurface(entrance: entrance)
                .ignoresSafeArea()
                .accessibilityLabel("The world")
            if !entrance.menu.isOpen {
                ScreenControls(engine: entrance.engine)
            }
            if entrance.menu.isOpen {
                ScreenMenu(entrance: entrance)
                    .transition(.move(edge: .trailing).combined(with: .opacity))
            }
        }
        #if os(iOS)
        // Use the same gamepad callbacks in the world and its menu.
        .handlesGameControllerEvents(matching: .gamepad)
        #endif
        .background(.black)
        .animation(.snappy, value: entrance.menu.isOpen)
        .onChange(of: entrance.farewell) { _, farewell in
            if farewell != nil {
                entrance.leave()
            }
        }
    }
}
