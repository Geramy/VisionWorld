import Foundation
import Observation

/// Which server the player visits next. It changes only when a tester types another one.
@MainActor @Observable
final class ServerChoice {
    /// Whether there are others to meet, or the player is alone.
    private(set) var hasServer: Bool
    /// The server that a tester chose on the settings page.
    private(set) var testServer = VWTestServerField.address
    @ObservationIgnored private let engine: VWWorldEngine

    init(engine: VWWorldEngine) {
        self.engine = engine
        hasServer = engine.findServer()
    }

    /// Never while the world is open.
    func look() {
        hasServer = engine.findServer()
        testServer = VWTestServerField.address
    }

    /// Right before the player enters.
    func settle() {
        if testServer != nil {
            VWTestServerField.settlePerson()
            look()
        }
    }

    var welcome: LocalizedStringResource {
        if let testServer {
            return "Enter takes you to the test server \(testServer)."
        }
        return hasServer
            ? "Step into a world that you share with everyone else."
            : "Explore the world on your own. This version cannot meet other people yet."
    }
}
