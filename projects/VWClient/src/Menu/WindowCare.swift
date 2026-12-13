import Observation
import SwiftUI

/// Gives the player a window when they need one and takes it away when they do not.
@MainActor @Observable
final class WindowCare {
    static let group = "Entrance"

    private struct Actions {
        let open: OpenWindowAction
        let close: DismissWindowAction
    }

    @ObservationIgnored private let keeper = VWWindowKeeping()
    @ObservationIgnored private var actions: Actions?
    @ObservationIgnored private var shown: Set<UUID> = []
    @ObservationIgnored private var isAwakeForOne = false
    /// The window that the player used last. Any other closes itself.
    private(set) var current: UUID?

    /// One closes only to open again before the player.
    @ObservationIgnored var isMoving = false

    var hasWindow: Bool { !shown.isEmpty }

    /// Any window can hand these over. They keep working after it has closed.
    func use(open: OpenWindowAction, close: DismissWindowAction) {
        actions = Actions(open: open, close: close)
    }

    func bringToPlayer() {
        VWClientEngine.log("The player cannot see the window, so it opens again")
        isMoving = true
        actions?.close(id: Self.group)
    }

    /// Waits only as long as a player would.
    func waitForOne() async {
        for _ in 0..<20 where !hasWindow {
            try? await Task.sleep(for: .milliseconds(100))
        }
    }

    /// Without a window or a world, the system would stop the app before it can open one.
    func stayAwakeForOne() {
        guard !hasWindow else { return }
        let app = UIApplication.shared
        let wish = app.beginBackgroundTask()
        isAwakeForOne = true
        Task {
            await waitForOne()
            isAwakeForOne = false
            app.endBackgroundTask(wish)
        }
    }

    /// Returns whether this is news.
    @discardableResult
    func window(_ id: UUID, isShown: Bool) -> Bool {
        if isShown {
            return shown.insert(id).inserted
        }
        if current == id {
            current = nil
        }
        return shown.remove(id) != nil
    }

    func use(_ window: UUID) {
        if isSpare(window) {
            VWClientEngine.log("Closing a spare window")
        }
        current = window
    }

    func isSpare(_ window: UUID) -> Bool { current != nil && current != window }

    /// Call it a few times a second.
    func tend(isInWorld: Bool, isMenuOpen: Bool) {
        // A player who closed the last window or went elsewhere wants no new one.
        guard let actions, isAwakeForOne || UIApplication.shared.applicationState == .active
        else { return }
        switch keeper.next(
            inWorld: isInWorld, isMenuOpen: isMenuOpen, hasWindow: hasWindow,
            now: ProcessInfo.processInfo.systemUptime)
        {
        case .open:
            VWClientEngine.log("Opening a window")
            actions.open(id: Self.group)
        case .close:
            VWClientEngine.log("Closing the window")
            actions.close(id: Self.group)
        default:
            break
        }
    }
}
