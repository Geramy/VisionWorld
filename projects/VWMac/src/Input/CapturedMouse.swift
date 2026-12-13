import AppKit

/// While captured, the mouse has no pointer and only turns the view.
@MainActor
final class CapturedMouse {
    private let engine: VWScreenEngine
    private(set) var isCaptured = false

    init(engine: VWScreenEngine) {
        self.engine = engine
    }

    func capture() {
        guard !isCaptured else { return }
        isCaptured = true
        CGAssociateMouseAndMouseCursorPosition(0)
        NSCursor.hide()
    }

    func free() {
        guard isCaptured else { return }
        isCaptured = false
        CGAssociateMouseAndMouseCursorPosition(1)
        NSCursor.unhide()
    }

    func moved(_ event: NSEvent) {
        guard isCaptured else { return }
        // The view goes where the mouse goes, while a finger pulls the world.
        engine.turn(right: -event.deltaX, down: -event.deltaY)
    }
}
