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
    @ObservationIgnored private let sign: TroubleSign
    /// What is wrong in the world now, for the player. An open page hides the sign there.
    private(set) var trouble: String?
    /// Why the player could not do what they just asked for.
    @ObservationIgnored private var notice: Notice?

    /// `press` is what a button at the side does, and `open` opens a page.
    init(
        engine: VWWorldEngine, menu: WorldMenu, press: @escaping @MainActor (String) -> Void,
        open: @escaping @MainActor (String) -> Void
    ) {
        self.engine = engine
        sign = TroubleSign(engine: engine)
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
        engine.isMenuOpen = isMenuOpen
        engine.countWhatWaits()
        let trouble = engine.trouble(isInWorld: isInWorld)
        if let text = engine.takeNotice() {
            notice = Notice(text: text, ends: .now + .seconds(4))
        }
        if let words = engine.meterWords() {
            sign.show(words, symbol: "stopwatch")
        } else if let trouble {
            sign.show(trouble, symbol: "wifi.exclamationmark")
        } else {
            sign.show(notice.flatMap { $0.ends > .now ? $0.text : nil }, symbol: "exclamationmark.circle")
        }
        if self.trouble != trouble {
            self.trouble = trouble
        }
    }
}
