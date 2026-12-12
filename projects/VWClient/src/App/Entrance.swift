import Foundation
import Observation
import SwiftUI

/// Opens and closes the world, and keeps trying when it was asked for at launch.
@MainActor @Observable
final class Entrance {
    static let worldSpace = "World"

    enum Stage { case outside, opening, inside, leaving }

    let engine = VWClientEngine()
    let windows = WindowCare()
    private let sign: TroubleSign
    /// Tells the world that is opening from one that is still closing.
    private(set) var visit = 0
    private var drill: Task<Void, Never>?
    private(set) var stage = Stage.outside
    /// Why the world is not open, for the player.
    private(set) var problem: String?
    /// Launch with "-EnterOnLaunch YES" to enter without a tap.
    private(set) var entersByItself = UserDefaults.standard.bool(forKey: "EnterOnLaunch")

    init() {
        sign = TroubleSign(engine: engine)
        Task {
            while true {
                lookAfterThePlayer()
                try? await Task.sleep(for: .milliseconds(250))
            }
        }
    }

    private func lookAfterThePlayer() {
        let isInside = stage == .inside
        windows.tend(isInWorld: isInside, isMenuOpen: false)
        sign.show(engine.trouble(isInWorld: isInside))
    }

    func startDrill(leave: DismissImmersiveSpaceAction) {
        if drill == nil {
            drill = Task { await VisitDrill().run(self, leave: leave) }
        }
    }

    func enterByItself() {
        entersByItself = true
    }

    func enter(_ open: OpenImmersiveSpaceAction) async {
        guard stage == .outside else { return }
        stage = .opening
        visit += 1
        VWClientEngine.log("Opening the world")
        switch await open(id: Self.worldSpace) {
        case .opened:
            VWClientEngine.log("The world is open")
            stage = .inside
            problem = nil
            entersByItself = false
        case .userCancelled:
            failed(reason: "the player declined", "You chose not to enter.")
            entersByItself = false
        case .error:
            failed(reason: "the system refused", "The world could not be opened.")
        @unknown default:
            failed(reason: "unknown", "The world could not be opened.")
        }
    }

    func leave(_ dismiss: DismissImmersiveSpaceAction) async {
        guard stage == .inside else { return }
        stage = .leaving
        VWClientEngine.log("The player leaves")
        // Without a window the system would put the whole app away with the world.
        await windows.waitForOne()
        await dismiss()
        stage = .outside
    }

    /// The system can close the world too, such as when the headset comes off.
    func worldClosed(visit: Int, afterDrawing hasDrawn: Bool) {
        VWClientEngine.log("The world closed, \(hasDrawn ? "after" : "before") it drew anything")
        guard visit == self.visit else { return }
        stage = .outside
        windows.stayAwakeForOne()
        lookAfterThePlayer()
        if !hasDrawn {
            problem = "The world closed before it appeared."
            entersByItself = UserDefaults.standard.bool(forKey: "EnterOnLaunch")
        }
    }

    private func failed(reason: String, _ words: String) {
        VWClientEngine.log("The world did not open: \(reason)")
        stage = .outside
        problem = words
    }
}
