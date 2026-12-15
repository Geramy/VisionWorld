import Foundation
import Observation

/// Looks after somebody in the world, whatever device they have: tells them what is wrong,
/// paints the options that they hold, and opens the pages that they ask for there.
@MainActor @Observable
final class PlayerCare {
    private struct Notice {
        let text: String
        let ends: ContinuousClock.Instant
    }

    @ObservationIgnored private let engine: VWWorldEngine
    @ObservationIgnored private let menu: WorldMenu
    @ObservationIgnored private let sign: TroubleSign
    @ObservationIgnored private let open: @MainActor (String) -> Void
    /// What is wrong in the world now, for the player. An open page hides the sign there.
    private(set) var trouble: String?
    /// What to say to a player who had everything about them removed. The world has to close
    /// when it appears. It stays until the next visit.
    private(set) var farewell: LocalizedStringResource?
    /// Why the player could not do what they just asked for.
    @ObservationIgnored private var lemon: LemonConversation?
    #if VW_DEVELOPMENT
    @ObservationIgnored private var lemonMessage = LemonDevelopmentMessage(directory: LemonDevelopmentTrace.directory,
                                                                           interval: .seconds(1))
    #endif
    @ObservationIgnored private var notice: Notice?
    @ObservationIgnored private var microphoneKeys: MicrophoneKeys?
    @ObservationIgnored private var isInWorld = false

    /// `press` is what a button at the side does, and `open` opens a page.
    init(
        engine: VWWorldEngine, menu: WorldMenu, press: @escaping @MainActor (String) -> Void,
        open: @escaping @MainActor (String) -> Void
    ) {
        self.engine = engine
        self.menu = menu
        self.open = open
        sign = TroubleSign(engine: engine)
        microphoneKeys = MicrophoneKeys { [weak self] in
            // With the menu open the player may be writing.
            guard let self, isInWorld, !menu.isOpen else { return }
            engine.voice.pressMicrophone()
        }
        engine.setMenuPages(MenuPages.all.map(\.id))
        engine.onMenuAsked { page in
            Task { @MainActor in press(page) }
        }
        engine.onOptions { [weak engine] page in
            engine?.showOptions(OptionsPainter.paint(page), page: page)
        }
        engine.onWaypoint { [weak engine] sign in
            engine?.showWaypoint(WaypointPainter.paint(sign), sign: sign)
        }
        engine.onPageNeeded { page in
            Task { @MainActor in open(page) }
        }
        engine.chat.onTurning { person in
            Task { @MainActor in
                menu.conversation = VWAudience(kind: .friend, number: person)
                open("chat")
            }
        }
        engine.chat.onReporting { person, name, thing in
            Task { @MainActor in
                menu.reported = ReportedPerson(id: person, name: name, thing: thing)
                menu.conversation = VWAudience(kind: .nearby, number: 0)
                open("chat")
            }
        }
        // Launch with "-ImportFile <path>" to look at a file without the chooser.
        if let path = UserDefaults.standard.string(forKey: "ImportFile") {
            engine.importing.open(URL(fileURLWithPath: path))
        }
    }

    /// Call it a few times a second, and when the menu opens or closes. Right after entering,
    /// a window that still closes would take a page with it, so pages wait until `isSettled`.
    func look(isInWorld: Bool, isMenuOpen: Bool, isSettled: Bool = true) {
        if isInWorld, engine.friends.isRemoved != (farewell != nil) {
            farewell = engine.friends.isRemoved ? forgetPlayer() : nil
        }
        self.isInWorld = isInWorld
        engine.isMenuOpen = isMenuOpen
        engine.countWhatWaits()
        lookAtLemonBot(isInWorld: isInWorld)
        let trouble = engine.trouble(isInWorld: isInWorld)
        if let text = engine.takeNotice() ?? engine.voice.takeNotice() ?? VWGraphics.takeNotice() {
            notice = Notice(text: text, ends: .now + .seconds(4))
        }
        engine.importing.tend()
        if isInWorld, isSettled, engine.importing.takeNews() {
            open(MenuPage.importing.id)
        }
        let firstStep = engine.firstSteps.step(isInWorld: isInWorld, isMenuOpen: isMenuOpen)
        let priority: (String, String)?
        if let words = engine.meterWords() {
            priority = (words, "stopwatch")
        } else if let trouble {
            priority = (trouble, "wifi.exclamationmark")
        } else if let notice, notice.ends > .now {
            priority = (notice.text, "exclamationmark.circle")
        } else {
            priority = nil
        }
        showWorldSign(priority?.0 ?? (isMenuOpen ? nil : firstStep.words),
                      symbol: priority?.1 ?? firstStep.symbol,
                      allowInstructions: priority == nil && isInWorld && !isMenuOpen && engine.isConnected)
        if self.trouble != trouble {
            self.trouble = trouble
        }
    }

    private func showWorldSign(_ words: String?, symbol: String, allowInstructions: Bool) {
        #if VW_DEVELOPMENT
        let dismiss = engine.voice.takeDevelopmentMessageDismissal()
        let message = lemonMessage.update(ownBot: allowInstructions && engine.voice.ownBot != 0,
                                          dismiss: dismiss)
        engine.voice.setDevelopmentMessageShown(message != nil)
        if let message {
            sign.show(message, symbol: "wrench.and.screwdriver", privateMessage: true)
            return
        }
        #endif
        sign.show(words, symbol: symbol)
    }

    private func lookAtLemonBot(isInWorld: Bool) {
        let requested = engine.voice.takeRequestedBot()
        let fresh = engine.voice.takeFreshBot()
        guard isInWorld, engine.isConnected else {
            lemon?.end()
            lemon = nil
            return
        }
        lemon?.checkVisit()
        #if VW_DEVELOPMENT
        LemonDevelopmentTrace.clearIfScopeChanged(person: engine.friends.ownPerson, world: LemonConversation.world,
            machine: Lemonade.selected?.server.absoluteString ?? "", visit: VWLemonVisitNumber(engine))
        #endif
        if let session = lemon, session.phase == .failed {
            notice = Notice(text: session.status, ends: .now + .seconds(4))
            session.end()
        }
        let target = fresh != 0 ? fresh : requested
        guard target != 0, target == engine.voice.ownBot else { return }
        if let session = lemon, session.bot == target, session.canResume {
            if fresh == 0 && session.phase != .ended { session.end() }
            else { session.start(fresh: fresh != 0) }
            return
        }
        lemon?.end()
        let session = LemonConversation(engine: engine, bot: target)
        lemon = session
        session.start(fresh: fresh != 0)
    }

    /// What the player wrote on their phone for people nearby. They see that it was said.
    func sayNearby(_ text: String) -> Bool {
        guard !engine.friends.isGuest, engine.chat.write(text, to: .nearby) else { return false }
        notice = Notice(text: String(localized: "You said from your phone: \(text)"), ends: .now + .seconds(4))
        return true
    }

    /// The world has forgotten them already. Their settings stay.
    private func forgetPlayer() -> LocalizedStringResource {
        LemonMemory.forget(person: engine.friends.ownPerson, world: LemonConversation.world)
        engine.chat.forgetEverything()
        engine.chat.coversRudeWords = true
        VWTestServerField.forgetPerson()
        for key in ["DisplayName", "InventoryFolder", "Look", WelcomeModel.wasWelcomed] {
            UserDefaults.standard.removeObject(forKey: key)
        }
        menu.conversation = nil
        menu.reported = nil
        return engine.friends.isDeviceLeft
            ? "The world has forgotten you. Only the entry of this \(DeviceWords.name) is still in the Nexus network. You can enter again as someone new."
            : "Everything about you was removed. You can enter again as someone new."
    }
}
