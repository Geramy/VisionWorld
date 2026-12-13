import Foundation

/// Goes through the welcome by itself, for tests without hands. "-WelcomeAs dora" chooses that
/// person after "-WelcomeSeconds 6" and goes on to the next step after as many again.
/// "-WelcomePart face" opens the sliders of one part first.
@MainActor
enum WelcomeDrill {
    private static let settings = UserDefaults.standard
    private static let person = settings.string(forKey: "WelcomeAs")
    private static let seconds = max(settings.double(forKey: "WelcomeSeconds"), 6)

    static var part: LookPart? {
        let name = settings.string(forKey: "WelcomePart")
        return LookPart.allCases.first { "\($0)" == name }
    }

    static func run(choose: (String) -> Void = { _ in }, leave: () -> Void) async {
        guard let person else { return }
        try? await Task.sleep(for: .seconds(seconds))
        guard !Task.isCancelled else { return }
        choose(person)
        VWWorldEngine.log("Welcome: \(person) is chosen")
        try? await Task.sleep(for: .seconds(seconds))
        guard !Task.isCancelled else { return }
        leave()
    }
}
