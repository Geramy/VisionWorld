#if VW_DEVELOPMENT
import UIKit

/// Nobody but the system can make touches, so this goes straight to the engine.
extension WorldView: ScriptedHand {
    private static let finger: Int64 = -1
    private static let keys: [String: VWWalkKey] = ["w": .forward, "a": .left, "s": .back, "d": .right]

    func press(_ key: String, isDown: Bool) {
        if let walking = Self.keys[key] {
            entrance.engine.key(walking, isDown: isDown)
        } else if isDown {
            key == "escape" ? entrance.toggleMenu() : entrance.engine.jump()
        }
    }

    func touch(at spot: CGPoint, isRight: Bool) {
        entrance.engine.finger(Self.finger, downAt: spot, asksForOptions: isRight)
    }
    func drag(to spot: CGPoint) { entrance.engine.finger(Self.finger, movedTo: spot) }
    func lift(isRight: Bool) { entrance.engine.fingerUp(Self.finger) }
}
#endif
