import Foundation
import Observation

/// Opens and closes the world on a flat screen. The headset has another of the same name, so
/// that the pages of the menu fit both.
@MainActor @Observable
final class Entrance {
    enum Stage { case outside, inside }

    @ObservationIgnored let engine = VWScreenEngine()
    let menu = WorldMenu()
    let welcome = WelcomeModel()
    let server: ServerChoice
    private(set) var stage = Stage.outside
    @ObservationIgnored private var controller: ControllerMenuButton?
    private var care: PlayerCare?
    var trouble: String? { care?.trouble }
    var farewell: LocalizedStringResource? { care?.farewell }

    init() {
        server = ServerChoice(engine: engine)
        care = PlayerCare(
            engine: engine, menu: menu, press: { [weak self] in self?.pressMenu($0) },
            open: { [weak self] in self?.openMenu($0) })
        controller = ControllerMenuButton(command: { [weak self] command in
            guard let self, stage == .inside else { return }
            if menu.isOpen {
                menu.readController(command, close: closeMenu)
            } else {
                engine.controllerInWorld(command.inWorld)
            }
        }) { [weak self] in
            self?.toggleMenu()
            self?.menu.useController()
        }
        Task { [weak self] in
            while let self {
                look()
                try? await Task.sleep(for: .milliseconds(250))
            }
        }
        // Launch with "-EnterOnLaunch YES" to enter without a tap.
        if UserDefaults.standard.bool(forKey: "EnterOnLaunch") {
            enter()
        }
    }

    /// The world opens as soon as there is a view for it.
    func enter() {
        guard stage == .outside else { return }
        server.settle()
        stage = .inside
        menu.enterWorld()
    }

    func leave() {
        guard stage == .inside else { return }
        menu.leaveWorld()
        stage = .outside
        look()
    }

    /// After the player chose another server.
    func findServerAgain() {
        guard stage == .outside else { return }
        server.look()
    }

    func toggleMenu() { changeMenu { $0.toggle() } }
    func pressMenu(_ page: String) { changeMenu { $0.press(page) } }
    func openMenu(_ page: String) { changeMenu { $0.open(page) } }
    func closeMenu() { changeMenu { $0.close() } }

    private func changeMenu(_ step: (WorldMenu) -> Void) {
        guard stage == .inside else { return }
        step(menu)
        look()
    }

    private func look() {
        care?.look(isInWorld: stage == .inside, isMenuOpen: menu.isOpen)
    }
}
