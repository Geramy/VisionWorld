import Observation
import SwiftUI

/// Lets the player's paired phones write into the field that is open, and speak for them.
@MainActor @Observable
final class PhoneTyping {
    private struct Offer {
        let id: UUID
        let field: PhoneField
        let text: Binding<String>
    }

    /// Off when the player does not want their phones to write to people nearby by themselves.
    static let maySpeak = "PhoneMaySpeak"

    @ObservationIgnored private let writing: VWPhoneWriting
    /// The last one is on top, such as a note over the inventory.
    @ObservationIgnored private var offers: [Offer] = []
    @ObservationIgnored private var isMenuOpen = false
    /// The field that a phone has just written in.
    private var written: UUID?
    /// Says it to people nearby. False when that cannot be now.
    @ObservationIgnored var say: (String) -> Bool = { _ in false }
    @ObservationIgnored private var rest: Task<Void, Never>?

    init(_ phones: VWMyPhones) {
        writing = phones.writing
        writing.onWrite = { [weak self] in self?.write($0) }
        writing.onPress = { [weak self] in self?.offers.last?.field.press() }
        writing.onSay = { [weak self] in self?.say($0) ?? false }
    }

    /// Phones do nothing for glasses that nobody wears, and write into no page that nobody sees.
    /// Call it a few times a second.
    func look(isInWorld: Bool, isMenuOpen: Bool) {
        if self.isMenuOpen != isMenuOpen {
            self.isMenuOpen = isMenuOpen
            open()
        }
        let isAwake = isInWorld && UIApplication.shared.applicationState == .active
        if writing.isAwake != isAwake { writing.isAwake = isAwake }
        let maySpeak = UserDefaults.standard.object(forKey: Self.maySpeak) as? Bool ?? true
        if writing.maySpeak != maySpeak { writing.maySpeak = maySpeak }
    }

    func offer(_ field: PhoneField, id: UUID, text: Binding<String>) {
        let offer = Offer(id: id, field: field, text: text)
        if let place = offers.firstIndex(where: { $0.id == id }) {
            offers[place] = offer
            if place == offers.count - 1 { open() }
        } else {
            offers.append(offer)
            open()
        }
    }

    func take(back id: UUID) {
        let wasOnTop = offers.last?.id == id
        offers.removeAll { $0.id == id }
        if wasOnTop { open() }
    }

    /// Somebody may have written on the glasses.
    func look() { writing.look() }

    func isWriting(in id: UUID) -> Bool { written == id }

    private func open() {
        guard isMenuOpen, let offer = offers.last else {
            writing.closeField()
            return
        }
        writing.openField(
            offer.field.label, button: VWFieldButton(rawValue: offer.field.button.rawValue) ?? .none, hasManyLines: offer.field.hasManyLines,
            textNow: { offer.text.wrappedValue })
    }

    private func write(_ text: String) {
        guard let offer = offers.last else { return }
        offer.text.wrappedValue = text
        written = offer.id
        rest?.cancel()
        rest = Task {
            try? await Task.sleep(for: .seconds(3))
            if !Task.isCancelled { written = nil }
        }
    }
}
