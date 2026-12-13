import Observation
import UIKit

/// The text field that is open on the glasses, for a page to show. Nothing of it is stored.
@MainActor
@Observable
final class GlassesText {
    enum Button: Int { case none, done, send }

    /// Nil while no field is open.
    private(set) var label: String?
    private(set) var button = Button.none
    private(set) var hasManyLines = false
    /// There is text in it that the glasses show here only when somebody asks.
    private(set) var hidesText = false
    /// Changes whenever the glasses have another text than this page.
    private(set) var turns = 0
    private(set) var isInWorld = false
    private(set) var maySpeak = false
    private(set) var answer = VWSayAnswer.none
    private(set) var isSaying = false
    /// What the person is about to say. It stays while a field is open in between.
    var draft = ""

    private let field: VWGlassesField

    init(_ field: VWGlassesField) {
        self.field = field
        field.onNews = { [weak self] in self?.look() }
        look()
    }

    var text: String { field.text }

    func open() { field.open() }
    func type(_ text: String, at turns: Int) -> Bool { field.type(text, at: turns) }
    func submit(_ text: String, at turns: Int) { field.submit(text, at: turns) }

    func say() {
        isSaying = field.say(draft)
        answer = isSaying ? .none : .notNow
    }

    private func look() {
        label = field.label
        button = Button(rawValue: field.button.rawValue) ?? .none
        hasManyLines = field.hasManyLines
        hidesText = field.hidesText
        turns = field.turns
        isInWorld = field.isInWorld
        maySpeak = field.maySpeak
        guard isSaying else { return }
        answer = field.answer
        if answer == .said { draft = "" }
        // Without a connection no answer comes any more.
        if answer != .none || !isInWorld { isSaying = false }
    }
}
