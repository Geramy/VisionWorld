import GameController

/// Lets the M key and the X button of a game controller switch the microphone.
@MainActor
final class MicrophoneKeys {
    private var watches: [any NSObjectProtocol] = []

    init(current: GCController? = GCController.current, press: @escaping @MainActor () -> Void) {
        let pressed: @Sendable (Bool) -> Void = { isPressed in
            guard isPressed else { return }
            Task { @MainActor in press() }
        }
        watch(.GCControllerDidBecomeCurrent) { thing in
            Self.listen(to: thing as? GCController, pressed)
        }
        watch(.GCKeyboardDidConnect) { thing in
            Self.listen(to: thing as? GCKeyboard, pressed)
        }
        Self.listen(to: current, pressed)
        Self.listen(to: GCKeyboard.coalesced, pressed)
    }

    private nonisolated static func listen(
        to controller: GCController?, _ pressed: @escaping @Sendable (Bool) -> Void
    ) {
        controller?.extendedGamepad?.buttonX.pressedChangedHandler = { _, _, isPressed in pressed(isPressed) }
    }

    private nonisolated static func listen(
        to keyboard: GCKeyboard?, _ pressed: @escaping @Sendable (Bool) -> Void
    ) {
        let key = keyboard?.keyboardInput?.button(forKeyCode: .keyM)
        key?.pressedChangedHandler = { _, _, isPressed in pressed(isPressed) }
    }

    private func watch(_ name: Notification.Name, then act: @escaping @Sendable (Any?) -> Void) {
        watches.append(NotificationCenter.default.addObserver(
            forName: name, object: nil, queue: .main) { news in act(news.object) })
    }
}
