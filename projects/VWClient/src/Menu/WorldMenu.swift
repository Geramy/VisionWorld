import CoreGraphics
import Observation
import SwiftUI

/// The menu that the player opens in the world, and the pages it shows there and at
/// the entrance.
@MainActor @Observable
final class WorldMenu {
    @ObservationIgnored private let trail = VWMenuTrail(pages: MenuPages.all.map(\.id))

    struct ControllerInput {
        let press: ControllerMenuInput
        let page: String?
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
            let chatDetail = pages.last == MenuPage.chat.id && conversation != nil
            let inventoryDetail = pages.last == MenuPage.inventory.id && inventoryControllerEntry != nil
            controllerMenuBack(hasDetail: chatDetail || inventoryDetail, hasPage: !pages.isEmpty,
                               closeDetail: {
                                   if chatDetail { conversation = nil } else { inventoryControllerEntry = nil }
                               },
                               popPage: { pages.removeLast() }, closeMenu: close)
        } else {
            let press = ControllerMenuInput(
                number: (controllerInput?.press.number ?? 0) + 1, command: command == .toolbar ? .down : command)
            controllerInput = ControllerInput(press: press, page: pages.last)
        }
    }

    /// How high the first page is with all its rows.
    var homeHeight: CGFloat = 580
    /// The one that the chat page shows. Without one it lists them all.
    var conversation: VWAudience?
    var lemonBot: UInt64 = 0
    /// The inventory item whose actions the controller opened.
    var inventoryControllerEntry: VWEntryNumber?
    /// Whom the player is reporting after a held pinch at them.
    var reported: ReportedPerson?
    /// The pages that are open, without the first.
    var pages: [String] = [] {
        didSet {
            guard pages != oldValue else { return }
            if pages.last != MenuPage.inventory.id { inventoryControllerEntry = nil }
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
            inventoryControllerEntry = nil
        }
        if pages != trail.pages {
            pages = trail.pages
        }
    }
}

extension View {
    @MainActor
    func controllerMenuNavigation(_ menu: WorldMenu, page: String?, rows: [String]) -> some View {
        let active = menu.controllerIsActive && menu.pages.last == page
        let input = menu.controllerInput
        return controllerMenuNavigation(rows: rows, isActive: active,
                                        input: input?.page == page ? input?.press : nil)
    }
}

extension ControllerMenuButton.Command {
    var inWorld: VWControllerWorldCommand {
        switch self {
        case .up: .up
        case .down: .down
        case .left: .left
        case .right: .right
        case .accept: .accept
        case .back: .back
        case .toolbar: .toolbar
        case .target: .target
        }
    }
}
