#if VW_DEVELOPMENT
import Foundation

/// What can be pressed on one system.
@MainActor
protocol ScriptedHand: AnyObject {
    func press(_ key: String, isDown: Bool)
    /// Spots are from the top left, in points.
    func touch(at spot: CGPoint, isRight: Bool)
    func drag(to spot: CGPoint)
    func lift(isRight: Bool)
}

/// Pretends to press keys and the screen, for looking at the app where nobody sits. Launch with
/// "-ScriptedInput" and steps such as "12 key w 2.5; 15 drag 600 400 200 0 3; 18 right 640 500":
/// the second after entering, what, and then the key and how long, or where, how far and for
/// how long.
@MainActor
enum ScriptedInput {
    static func begin(with hand: some ScriptedHand) {
        for step in (UserDefaults.standard.string(forKey: "ScriptedInput") ?? "").split(separator: ";") {
            let words = step.split(separator: " ").map(String.init)
            guard words.count >= 3, let second = Double(words[0]) else { continue }
            Task { [weak hand] in
                try? await Task.sleep(for: .seconds(second))
                if let hand {
                    await run(words[1], Array(words.dropFirst(2)), with: hand)
                }
            }
        }
    }

    private static func run(_ what: String, _ words: [String], with hand: some ScriptedHand) async {
        let numbers = words.map { Double($0) ?? 0 }
        func number(_ index: Int, or other: Double = 0) -> Double {
            index < numbers.count ? numbers[index] : other
        }
        let spot = CGPoint(x: number(0), y: number(1))
        switch what {
        case "key":
            hand.press(words[0], isDown: true)
            await wait(number(1, or: 0.1))
            hand.press(words[0], isDown: false)
        case "click", "right":
            hand.touch(at: spot, isRight: what == "right")
            await wait(number(2, or: 0.1))
            hand.lift(isRight: what == "right")
        case "drag":
            let steps = 30
            hand.touch(at: spot, isRight: false)
            for i in 1...steps {
                await wait(1.0 / 60.0)
                let part = Double(i) / Double(steps)
                hand.drag(to: CGPoint(x: spot.x + number(2) * part, y: spot.y + number(3) * part))
            }
            await wait(number(4))
            hand.lift(isRight: false)
        default: break
        }
    }

    private static func wait(_ seconds: Double) async {
        try? await Task.sleep(for: .seconds(seconds))
    }
}
#endif
