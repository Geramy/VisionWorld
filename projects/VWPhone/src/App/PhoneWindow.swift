import SwiftUI

/// The world or the page before it, and over both the pages that fill the screen.
struct PhoneWindow: View {
    let entrance: Entrance
    let mode: ModeModel
    @State private var showsGlasses = false

    var body: some View {
        Group {
            if entrance.stage == .inside {
                ScreenWorld(entrance: entrance)
                    .persistentSystemOverlays(.hidden)
                    .statusBarHidden()
                    .defersSystemGestures(on: .all)
            } else if entrance.welcome.isOpen, mode.mode != .companion {
                ScreenWelcome(entrance: entrance) {
                    mode.choose(.player)
                    entrance.enter()
                }
            } else {
                HomePage(entrance: entrance, model: mode, showGlasses: { showsGlasses = true })
            }
        }
        .preferredColorScheme(.dark)
        .onOpenURL { entrance.engine.importing.open($0) }
        .task { await mode.follow() }
        .onChange(of: mode.mode) { _, now in
            // Nobody is in the world twice.
            if now == .companion { entrance.leave() }
        }
        .onChange(of: entrance.stage, initial: true) { _, stage in
            UIApplication.shared.isIdleTimerDisabled = stage == .inside
        }
        .sheet(isPresented: $showsGlasses) { GlassesPage(model: mode) }
    }
}
