import GameController

/// Lets the menu button of a game controller do what pinching and holding does.
@MainActor
final class ControllerMenuButton {
    private var watch: (any NSObjectProtocol)?

    init(current: GCController? = GCController.current, press: @escaping @MainActor () -> Void) {
        watch = NotificationCenter.default.addObserver(
            forName: .GCControllerDidBecomeCurrent, object: nil, queue: .main
        ) { news in
            Self.listen(to: news.object as? GCController, press: press)
        }
        Self.listen(to: current, press: press)
    }

    private nonisolated static func listen(
        to controller: GCController?, press: @escaping @MainActor () -> Void
    ) {
        controller?.extendedGamepad?.buttonMenu.pressedChangedHandler = { _, _, isPressed in
            guard isPressed else { return }
            Task { @MainActor in press() }
        }
    }
}
