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
    /// What is wrong in the world now, for the player. An open page hides the sign there.
    private(set) var trouble: String?
    /// What to say to a player who had everything about them removed. The world has to close
    /// when it appears. It stays until the next visit.
    private(set) var farewell: LocalizedStringResource?
    /// Why the player could not do what they just asked for.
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
        engine.onPageNeeded { page in
            Task { @MainActor in open(page) }
        }
        engine.chat.onTurning { person in
            Task { @MainActor in
                menu.conversation = VWAudience(kind: .friend, number: person)
                open("chat")
            }
        }
        engine.chat.onReporting { person, name in
            Task { @MainActor in
                menu.reported = ReportedPerson(id: person, name: name)
                menu.conversation = VWAudience(kind: .nearby, number: 0)
                open("chat")
            }
        }
    }

    /// Call it a few times a second, and when the menu opens or closes.
    func look(isInWorld: Bool, isMenuOpen: Bool) {
        if isInWorld, engine.friends.isRemoved != (farewell != nil) {
            farewell = engine.friends.isRemoved ? forgetPlayer() : nil
        }
        self.isInWorld = isInWorld
        engine.isMenuOpen = isMenuOpen
        engine.countWhatWaits()
        let trouble = engine.trouble(isInWorld: isInWorld)
        if let text = engine.takeNotice() ?? engine.voice.takeNotice() {
            notice = Notice(text: text, ends: .now + .seconds(4))
        }
        let firstStep = engine.firstSteps.step(isInWorld: isInWorld, isMenuOpen: isMenuOpen)
        if let words = engine.meterWords() {
            sign.show(words, symbol: "stopwatch")
        } else if let trouble {
            sign.show(trouble, symbol: "wifi.exclamationmark")
        } else if let notice, notice.ends > .now {
            sign.show(notice.text, symbol: "exclamationmark.circle")
        } else {
            sign.show(isMenuOpen ? nil : firstStep.words, symbol: firstStep.symbol)
        }
        if self.trouble != trouble {
            self.trouble = trouble
        }
    }

    /// The world has forgotten them already. Their settings stay.
    private func forgetPlayer() -> LocalizedStringResource {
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
