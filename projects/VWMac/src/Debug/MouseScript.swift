#if VW_DEVELOPMENT
import AppKit

/// Sends events through the window, as the system does.
extension WorldView: ScriptedHand {
    private static let codes: [String: UInt16] = [
        "w": 13, "a": 0, "s": 1, "d": 2, "space": WorldKeys.space, "c": WorldKeys.c, "escape": WorldKeys.escape,
    ]

    func press(_ key: String, isDown: Bool) {
        guard let window, let code = Self.codes[key] else { return }
        NSEvent.keyEvent(
            with: isDown ? .keyDown : .keyUp, location: .zero, modifierFlags: [],
            timestamp: ProcessInfo.processInfo.systemUptime, windowNumber: window.windowNumber, context: nil,
            characters: "", charactersIgnoringModifiers: "", isARepeat: false, keyCode: code
        ).map(window.sendEvent)
    }

    func touch(at spot: CGPoint, isRight: Bool) { send(isRight ? .rightMouseDown : .leftMouseDown, at: spot) }
    func drag(to spot: CGPoint) { send(.leftMouseDragged, at: spot) }
    func lift(isRight: Bool) { send(isRight ? .rightMouseUp : .leftMouseUp, at: .zero) }

    private func send(_ type: NSEvent.EventType, at spot: CGPoint) {
        guard let window else { return }
        NSEvent.mouseEvent(
            with: type, location: convert(spot, to: nil), modifierFlags: [],
            timestamp: ProcessInfo.processInfo.systemUptime, windowNumber: window.windowNumber,
            context: nil, eventNumber: 0, clickCount: 1, pressure: 1
        ).map(window.sendEvent)
    }
}
#endif
