import Foundation
import Observation
import SwiftUI

/// Opens and closes the world, and keeps trying when it was asked for at launch.
@MainActor @Observable
final class Entrance {
    static let worldSpace = "World"

    enum Stage { case outside, opening, inside, leaving }

    private struct Notice {
        let text: String
        let ends: ContinuousClock.Instant
    }

    let engine = VWClientEngine()
    let windows = WindowCare()
    let menu = WorldMenu()
    /// Whether there are others to meet, or the player is alone.
    private(set) var hasServer: Bool
    /// The server that a tester chose on the settings page.
    private(set) var testServer = VWTestServerField.address
    /// The conversation that the chat page shows. Without one it lists them all.
    var conversation: VWAudience?
    private let sign: TroubleSign
    private var controller: ControllerMenuButton?
    private var drill: Task<Void, Never>?
    /// Tells the world that is opening from one that is still closing.
    private(set) var visit = 0
    private var enteredAt: ContinuousClock.Instant?
    private(set) var stage = Stage.outside {
        didSet { stage == .inside ? menu.enterWorld() : menu.leaveWorld() }
    }
    /// Whether the window is the menu and not the entrance. It changes only while
    /// nobody sees the window.
    private(set) var showsMenu = false
    /// Why the world is not open, for the player.
    private(set) var problem: LocalizedStringResource?
    /// What is wrong in the world now, for the player. The window hides the sign there.
    private(set) var trouble: String?
    /// Why the player could not do what they just asked for.
    @ObservationIgnored private var notice: Notice?
    /// Launch with "-EnterOnLaunch YES" to enter without a tap.
    private(set) var entersByItself = UserDefaults.standard.bool(forKey: "EnterOnLaunch")

    init() {
        hasServer = engine.findServer()
        sign = TroubleSign(engine: engine)
        controller = ControllerMenuButton { [weak self] in self?.toggleMenu() }
        engine.setMenuPages(MenuPages.all.map(\.id))
        engine.onMenuAsked { [weak self] page in
            Task { @MainActor in self?.pressMenu(page) }
        }
        engine.onOptions { [weak self] page in
            self?.engine.showOptions(OptionsPainter.paint(page), page: page)
        }
        engine.onNameMissing { [weak self] page in
            Task { @MainActor in self?.openMenu(page) }
        }
        engine.chat.onTurning { [weak self] person in
            Task { @MainActor in self?.openChat(with: VWAudience(kind: .friend, number: person)) }
        }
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
        engine.isMenuOpen = menu.isOpen
        engine.countWhatWaits()
        let trouble = engine.trouble(isInWorld: isInside)
        if let text = engine.takeNotice() {
            notice = Notice(text: text, ends: .now + .seconds(4))
        }
        if let trouble {
            sign.show(trouble, symbol: "wifi.exclamationmark")
        } else {
            sign.show(notice.flatMap { $0.ends > .now ? $0.text : nil }, symbol: "exclamationmark.circle")
        }
        if self.trouble != trouble {
            self.trouble = trouble
        }
    }

    /// After the player chose another server.
    func findServerAgain() {
        guard stage == .outside else { return }
        hasServer = engine.findServer()
        testServer = VWTestServerField.address
    }

    func toggleMenu() {
        menu.toggle()
        menuChanged()
    }

    /// What a button at the side does.
    func pressMenu(_ page: String) {
        menu.press(page)
        menuChanged()
    }

    func openMenu(_ page: String) {
        menu.open(page)
        menuChanged()
    }

    func openChat(with audience: VWAudience) {
        conversation = audience
        openMenu("chat")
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
        if testServer != nil {
            VWTestServerField.settlePerson()
            findServerAgain()
        }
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
