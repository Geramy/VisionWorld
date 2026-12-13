import SwiftUI

/// The world or the page before it, and over both the pages that fill the screen.
struct PhoneWindow: View {
    let entrance: Entrance
    let mode: ModeModel
    @Environment(\.scenePhase) private var phase
    @State private var showsGlasses = false

    var body: some View {
        Group {
            if entrance.stage == .inside {
                ScreenWorld(entrance: entrance)
                    .persistentSystemOverlays(.hidden)
                    .statusBarHidden()
                    .defersSystemGestures(on: .all)
            } else if entrance.welcome.isOpen {
                ScreenWelcome(entrance: entrance) {
                    mode.play()
                    entrance.enter()
                }
            } else {
                HomePage(entrance: entrance, model: mode, showGlasses: { showsGlasses = true })
            }
        }
        .preferredColorScheme(.dark)
        .onOpenURL { entrance.engine.importing.open($0) }
        .task { await mode.follow() }
        .onChange(of: entrance.stage == .inside || entrance.welcome.isOpen, initial: true) { _, isBusy in
            mode.hold(isBusy)
        }
        .onChange(of: entrance.stage, initial: true) { _, stage in
            UIApplication.shared.isIdleTimerDisabled = stage == .inside
        }
        // The pictures that the system keeps of open apps must not show what somebody writes.
        .overlay { if phase != .active, mode.mode == .companion { Backdrop() } }
        .sheet(isPresented: $showsGlasses) { GlassesPage(model: mode) }
    }
}
