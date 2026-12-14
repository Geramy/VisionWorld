import Foundation
import Observation
import SwiftUI
import simd

/// Opens and closes the world, and keeps trying when it was asked for at launch.
@MainActor @Observable
final class Entrance {
    static let worldSpace = "World"

    enum Stage { case outside, opening, inside, leaving }

    let engine = VWClientEngine()
    let phones = VWMyPhones()
    let windows = WindowCare()
    let menu = WorldMenu()
    @ObservationIgnored let pageUse = PageUse()
    let welcome = WelcomeModel()
    let server: ServerChoice
    let phoneTyping: PhoneTyping
    private var care: PlayerCare?
    private var controller: ControllerMenuButton?
    private var drill: Task<Void, Never>?
    /// Tells the world that is opening from one that is still closing.
    private(set) var visit = 0
    private var enteredAt: ContinuousClock.Instant?
    /// Where the window with a page hangs in the player's room.
    @ObservationIgnored private var pageMiddle: simd_float3?
    private(set) var stage = Stage.outside {
        didSet { stage == .inside ? menu.enterWorld() : menu.leaveWorld() }
    }
    /// Whether the window is the menu and not the entrance. It changes only while
    /// nobody sees the window.
    private(set) var showsMenu = false
    /// Why the world is not open, for the player.
    private(set) var problem: LocalizedStringResource?
    var trouble: String? { care?.trouble }
    /// Whether the player sees the hands of their avatar as their own.
    private(set) var wearsHands = false
    var farewell: LocalizedStringResource? { care?.farewell }
    /// Launch with "-EnterOnLaunch YES" to enter without a tap.
    private(set) var entersByItself = UserDefaults.standard.bool(forKey: "EnterOnLaunch")

    init() {
        server = ServerChoice(engine: engine)
        phoneTyping = PhoneTyping(phones)
        care = PlayerCare(
            engine: engine, menu: menu, press: { [weak self] in self?.pressMenu($0) },
            open: { [weak self] in self?.openMenu($0) })
        phoneTyping.say = { [weak self] in self?.care?.sayNearby($0) ?? false }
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
        #if VW_PERSONA_TEST
            Task { await PersonaTrial().run(self) }
        #endif
        Task {
            while true {
                lookAfterThePlayer()
                try? await Task.sleep(for: .milliseconds(250))
            }
        }
    }

    private func lookAfterThePlayer() {
        let isInside = stage == .inside
        windows.tend(isInWorld: isInside, isMenuOpen: menu.isOpen)
        care?.look(isInWorld: isInside, isMenuOpen: menu.isOpen, isSettled: isSettled)
        phoneTyping.look(isInWorld: isInside, isMenuOpen: menu.isOpen)
        if wearsHands != (isInside && engine.avatarEditor.wearsHands) {
            wearsHands.toggle()
        }
    }

    /// After the player chose another server.
    func findServerAgain() {
        guard stage == .outside else { return }
        server.look()
    }

    func toggleMenu() {
        menu.toggle()
        menuChanged()
    }

    /// What a round button does. A page that the player cannot see comes to them first.
    func pressMenu(_ page: String) {
        let isUnseen = menu.isOpen && !(pageMiddle.map(engine.seesPage(at:)) ?? true)
        if !isUnseen || menu.pages.last ?? "" != page {
            menu.press(page)
            menuChanged()
        }
        if isUnseen, menu.isOpen {
            windows.bringToPlayer()
        }
    }

    /// The system puts each new window in front of the head, and no app can move one. So a page
    /// comes after the player by closing and opening again.
    func pageHangs(at middle: simd_float3) {
        guard stage == .inside, menu.isOpen, !windows.isMoving else { return }
        pageMiddle = middle
        // Closing the page would end the pairing with a phone.
        if engine.pageMustCome(from: middle, isInUse: pageUse.isInUse || phones.news.isPageOpen) {
            windows.bringToPlayer()
        }
    }

    func openMenu(_ page: String) {
        menu.open(page)
        menuChanged()
    }

    func closeMenu() {
        menu.close()
        menuChanged()
    }

    private func menuChanged() {
        let page = menu.pages.last.map { " at \($0)" } ?? ""
        VWClientEngine.log(menu.isOpen ? "The menu opens\(page)" : "The menu closes")
        showsMenu = showsMenu || menu.isOpen
        lookAfterThePlayer()
    }

    /// The player can close the window with the system's own button, and ask for one by
    /// opening the app again while they are in the world.
    func window(_ id: UUID, isShown: Bool) {
        guard windows.window(id, isShown: isShown) else { return }
        if isShown {
            pageMiddle = nil
            if !windows.isMoving {
                engine.pageOpens()
            }
        }
        if windows.isMoving {
            windows.isMoving = !isShown
            lookAfterThePlayer()
            return
        }
        if menu.isOpen ? !windows.hasWindow : isShown && isSettled {
            toggleMenu()
        }
    }

    /// Right after entering, windows can also appear that the system kept from before.
    private var isSettled: Bool {
        guard stage == .inside, let enteredAt else { return false }
        return ContinuousClock.now - enteredAt > .seconds(3)
    }

    func startDrill(leave: DismissImmersiveSpaceAction) {
        if drill == nil {
            drill = Task { await VisitDrill().run(self, leave: leave) }
        }
    }

    func enterByItself() {
        entersByItself = true
    }

    func enter(_ open: OpenImmersiveSpaceAction) async {
        guard stage == .outside else { return }
        server.settle()
        stage = .opening
        visit += 1
        VWClientEngine.log("Opening the world")
        switch await open(id: Self.worldSpace) {
        case .opened:
            VWClientEngine.log("The world is open")
            stage = .inside
            enteredAt = .now
            problem = nil
            entersByItself = false
        case .userCancelled:
            failed(reason: "the player declined", "You chose not to enter.")
            entersByItself = false
        case .error:
            failed(reason: "the system refused", "The world could not be opened.")
        @unknown default:
            failed(reason: "unknown", "The world could not be opened.")
        }
    }

    func leave(_ dismiss: DismissImmersiveSpaceAction) async {
        guard stage == .inside else { return }
        stage = .leaving
        showsMenu = false
        VWClientEngine.log("The player leaves")
        // Without a window the system would put the whole app away with the world.
        await windows.waitForOne()
        await dismiss()
        stage = .outside
    }

    /// The system can close the world too, such as when the headset comes off.
    func worldClosed(visit: Int, afterDrawing hasDrawn: Bool) {
        VWClientEngine.log("The world closed, \(hasDrawn ? "after" : "before") it drew anything")
        guard visit == self.visit else { return }
        stage = .outside
        showsMenu = false
        windows.stayAwakeForOne()
        lookAfterThePlayer()
        if !hasDrawn {
            problem = "The world closed before it appeared."
            entersByItself = UserDefaults.standard.bool(forKey: "EnterOnLaunch")
        }
    }

    private func failed(reason: String, _ words: LocalizedStringResource) {
        VWClientEngine.log("The world did not open: \(reason)")
        stage = .outside
        problem = words
    }
}
