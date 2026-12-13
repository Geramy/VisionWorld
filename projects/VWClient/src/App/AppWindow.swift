import GameController
import SwiftUI

/// The only window: the entrance outside the world, and the menu inside.
struct AppWindow: View {
    @Bindable var menu: WorldMenu
    let entrance: Entrance

    @Environment(\.openWindow) private var openWindow
    @Environment(\.dismissWindow) private var dismissWindow
    @Environment(\.dismissImmersiveSpace) private var dismissImmersiveSpace
    @Environment(\.dismiss) private var dismiss
    @Environment(\.scenePhase) private var scenePhase
    @State private var window = UUID()

    init(entrance: Entrance) {
        self.entrance = entrance
        menu = entrance.menu
    }

    /// In the world narrow enough to leave the small map free, and no higher than needed.
    private var size: CGSize {
        let height: CGFloat = 680
        guard entrance.showsMenu else {
            return entrance.welcome.isOpen ? Welcome.size : CGSize(width: 560, height: height)
        }
        return CGSize(width: 480, height: menu.pages.isEmpty ? min(menu.homeHeight, height) : height)
    }

    var body: some View {
        NavigationStack(path: $menu.pages) {
            Group {
                if entrance.showsMenu {
                    MenuHome(entrance: entrance)
                } else {
                    EntranceHome(entrance: entrance, isInUse: entrance.windows.current == window)
                }
            }
            .navigationDestination(for: String.self) { id in
                if let page = MenuPages.page(id) {
                    page.titled
                }
            }
        }
        .environment(entrance)
        .frame(width: size.width, height: size.height)
        .modifier(PageWatch(entrance: entrance))
        .handlesGameControllerEvents(matching: .gamepad)
        .onOpenURL { entrance.engine.importing.open($0) }
        .onChange(of: scenePhase, initial: true) {
            VWClientEngine.log("The window is \(scenePhase)")
            entrance.window(window, isShown: scenePhase != .background)
            if scenePhase == .active {
                entrance.windows.use(window)
            }
        }
        .onAppear {
            entrance.windows.use(open: openWindow, close: dismissWindow)
            entrance.startDrill(leave: dismissImmersiveSpace)
        }
        .onDisappear { entrance.window(window, isShown: false) }
        .onChange(of: entrance.farewell) { _, farewell in
            if farewell != nil {
                Task { await entrance.leave(dismissImmersiveSpace) }
            }
        }
        .onChange(of: entrance.windows.isSpare(window)) { _, isSpare in
            if isSpare {
                dismiss()
            }
        }
    }
}
