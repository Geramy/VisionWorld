import Foundation
import Observation

/// Which step of the welcome is shown. Newcomers see all of them once, before the world, and
/// anybody can come back to them.
@MainActor @Observable
final class WelcomeModel {
    enum Step: String, CaseIterable { case look, voice }

    static let wasWelcomed = "WasWelcomed"

    private(set) var steps: [Step] = []
    /// Whether the world comes after the last step. Otherwise somebody came back to change one thing.
    private(set) var leadsIn = false
    private(set) var step: Step?
    var isOpen: Bool { step != nil }
    var isLast: Bool { step == steps.last }
    var isFirst: Bool { step == steps.first }

    init() {
        let settings = UserDefaults.standard
        // Tests go straight into the world.
        if !settings.bool(forKey: Self.wasWelcomed), !settings.bool(forKey: "EnterOnLaunch"),
           settings.integer(forKey: "DrillVisits") == 0 {
            open()
            // Launch with "-WelcomeStep look" to begin there.
            step = settings.string(forKey: "WelcomeStep").flatMap(Step.init) ?? step
        }
    }

    func open() {
        leadsIn = true
        steps = Step.allCases
        step = steps.first
    }

    /// Only that one.
    func open(at step: Step) {
        leadsIn = false
        steps = [step]
        self.step = step
    }

    /// Goes on to the next step, and closes after the last.
    func next() { go(by: 1) }
    func back() { go(by: -1) }

    func close() {
        step = nil
        UserDefaults.standard.set(true, forKey: Self.wasWelcomed)
    }

    private func go(by count: Int) {
        guard let step, let index = steps.firstIndex(of: step) else { return }
        if steps.indices.contains(index + count) {
            self.step = steps[index + count]
        } else if count > 0 {
            close()
        }
    }
}
