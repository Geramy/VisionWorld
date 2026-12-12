#if VW_PERSONA_TEST
import Foundation

/// Tries the video of the wearer's Persona before and inside the world, for a minute. Only
/// with "-PersonaTest YES" in an app that was built with VW_PERSONA_TEST.
@MainActor
struct PersonaTrial {
    private static let secondsInside = 60
    private static let mostSeconds = 300
    private static let secondsPerReport = 5

    private let isWanted = UserDefaults.standard.bool(forKey: "PersonaTest")

    func run(_ entrance: Entrance) async {
        guard isWanted else { return }
        let probe = PersonaProbe()
        guard await probe.start() else { return }
        var inside = 0
        for _ in stride(from: 0, to: Self.mostSeconds, by: Self.secondsPerReport) where inside < Self.secondsInside {
            let wasInside = entrance.stage == .inside
            try? await Task.sleep(for: .seconds(Self.secondsPerReport))
            let isInside = entrance.stage == .inside
            probe.report(during: isInside && wasInside ? "in the world" : isInside ? "entering" : "at the entrance")
            inside += isInside ? Self.secondsPerReport : 0
        }
        probe.stop()
    }
}
#endif
