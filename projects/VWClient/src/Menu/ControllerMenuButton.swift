import GameController

/// Lets the menu button of a game controller do what pinching and holding does.
@MainActor
final class ControllerMenuButton {
    private var watch: (any NSObjectProtocol)?

    init(press: @escaping @MainActor () -> Void) {
        watch = NotificationCenter.default.addObserver(
            forName: .GCControllerDidBecomeCurrent, object: nil, queue: .main
        ) { news in
            let pad = (news.object as? GCController)?.extendedGamepad
            pad?.buttonMenu.pressedChangedHandler = { _, _, isPressed in
                guard isPressed else { return }
                Task { @MainActor in press() }
            }
        }
    }
}
