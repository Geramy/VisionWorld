import Foundation
import Observation
import SwiftUI

/// Opens and closes the world, and keeps trying when it was asked for at launch.
@MainActor @Observable
final class Entrance {
    static let worldSpace = "World"

    enum Stage { case outside, opening, inside }

    let engine = VWClientEngine()
    private(set) var stage = Stage.outside
    /// Why the world is not open, for the player.
    private(set) var problem: String?
    /// The window that the player used last. Any other closes itself.
    private(set) var window: UUID?
    /// Launch with "-EnterOnLaunch YES" to enter without a tap.
    private(set) var entersByItself = UserDefaults.standard.bool(forKey: "EnterOnLaunch")

    func use(window: UUID) {
        if self.window != nil, self.window != window {
            VWClientEngine.log("Closing a spare window")
        }
        self.window = window
    }

    func enter(_ open: OpenImmersiveSpaceAction) async {
        guard stage == .outside else { return }
        stage = .opening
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
        VWClientEngine.log("The player leaves")
        await dismiss()
        stage = .outside
    }

    /// The system can close the world too, such as when the headset comes off.
    func worldClosed(afterDrawing hasDrawn: Bool) {
        VWClientEngine.log("The world closed, \(hasDrawn ? "after" : "before") it drew anything")
        stage = .outside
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
