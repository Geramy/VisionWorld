import CoreGraphics
import Observation

/// The menu that the player opens in the world, and the pages it shows there and at
/// the entrance.
@MainActor @Observable
final class WorldMenu {
    @ObservationIgnored private let trail = VWMenuTrail(pages: MenuPages.all.map(\.id))

    struct ControllerInput: Equatable {
        var number = 0
        var command = ControllerMenuButton.Command.down
        var page: String?
    }

    private(set) var isOpen = false
    private(set) var controllerIsActive = false
    private(set) var controllerInput: ControllerInput?

    func useController() { controllerIsActive = isOpen }

    func readController(_ command: ControllerMenuButton.Command, close: () -> Void) {
        guard isOpen else { return }
        guard command != .target else { return }
        useController()
        if command == .back {
            if pages.isEmpty { close() } else { pages.removeLast() }
        } else {
            controllerInput = ControllerInput(
                number: (controllerInput?.number ?? 0) + 1, command: command == .toolbar ? .down : command, page: pages.last)
        }
    }

    /// How high the first page is with all its rows.
    var homeHeight: CGFloat = 580
    /// The one that the chat page shows. Without one it lists them all.
    var conversation: VWAudience?
    /// Whom the player is reporting after a held pinch at them.
    var reported: ReportedPerson?
    /// The pages that are open, without the first.
    var pages: [String] = [] {
        didSet {
            guard pages != oldValue else { return }
            trail.show(pages)
            take()
        }
    }

    func enterWorld() { change { $0.enterWorld() } }
    func leaveWorld() { change { $0.leaveWorld() } }
    func toggle() { change { $0.toggle() } }
    func close() { change { $0.close() } }
    /// Opens it at the page, or closes it when it is there already. "" is the first page.
    func press(_ page: String) { change { $0.press(page) } }
    /// Opens it at the page, with the first one behind.
    func open(_ page: String) { change { $0.open(page) } }

    private func change(_ step: (VWMenuTrail) -> Void) {
        step(trail)
        take()
    }

    private func take() {
        isOpen = trail.isOpen
        if !isOpen {
            controllerIsActive = false
            controllerInput = nil
        }
        if pages != trail.pages {
            pages = trail.pages
        }
    }
}
