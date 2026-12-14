import GameController
import Synchronization

/// Receives one menu command for a press or a stick pushed out of the middle.
@MainActor
final class ControllerMenuButton {
    enum Command: Equatable {
        case up, down, left, right, accept, back, toolbar, target
    }

    private var watch: (any NSObjectProtocol)?
    private weak var pad: GCExtendedGamepad?
    private let command: @MainActor (Command) -> Void
    private let press: @MainActor () -> Void

    init(
        current: GCController? = GCController.current, notifications: NotificationCenter = .default,
        command: @escaping @MainActor (Command) -> Void = { _ in }, press: @escaping @MainActor () -> Void
    ) {
        self.command = command
        self.press = press
        watch = notifications.addObserver(
            forName: .GCControllerDidBecomeCurrent, object: nil, queue: .main
        ) { [weak self] news in
            MainActor.assumeIsolated {
                self?.listen(to: news.object as? GCController)
            }
        }
        listen(to: current)
    }

    private func listen(to controller: GCController?) {
        let gamepad = controller?.extendedGamepad
        guard gamepad !== pad else { return }
        pad = gamepad
        guard let gamepad else { return }
        listen(to: gamepad.buttonMenu) { $0.press() }
        listen(to: gamepad.buttonA) { $0.command(.accept) }
        listen(to: gamepad.buttonB) { $0.command(.back) }
        listen(to: gamepad.buttonY) { $0.command(.target) }
        listen(to: gamepad.dpad, showsToolbar: true)
        listen(to: gamepad.leftThumbstick)
        listen(to: gamepad.rightThumbstick)
    }

    private func listen(
        to button: GCControllerButtonInput, press: @escaping @MainActor (ControllerMenuButton) -> Void
    ) {
        button.pressedChangedHandler = { [weak self, weak pad] _, _, isPressed in
            guard isPressed else { return }
            Task { @MainActor in
                guard let self, let pad, self.pad === pad else { return }
                press(self)
            }
        }
    }

    private func listen(to direction: GCControllerDirectionPad, showsToolbar: Bool = false) {
        let state = Mutex(Direction())
        direction.valueChangedHandler = { [weak self, weak pad] _, x, y in
            guard let next = state.withLock({ $0.read(x: x, y: y) }) else { return }
            Task { @MainActor in
                guard let self, let pad, self.pad === pad else { return }
                self.command(showsToolbar && next == .down ? .toolbar : next)
            }
        }
    }

    private struct Direction {
        private var isReady = true

        mutating func read(x: Float, y: Float) -> Command? {
            let push = max(abs(x), abs(y))
            if push < 0.3 { isReady = true }
            guard isReady, push >= 0.6 else { return nil }
            isReady = false
            if abs(x) > abs(y) { return x > 0 ? .right : .left }
            return y > 0 ? .up : .down
        }
    }
}
