import SwiftUI

/// A text field that the player can also fill on their paired phone.
struct PhoneField {
    enum Button: Int { case none, done, send }

    let label: String
    var hasManyLines = false
    /// Whom the text goes to, if it goes to somebody. Another one makes it another field.
    var receiver = ""
    var button = Button.none
    var press: () -> Void = {}
}

extension View {
    /// Offers a field to the player's phones as long as this is on the page. Without this no
    /// phone hears of a field. Never for passwords, or for what leads to another server.
    func phoneMayType(into text: Binding<String>, while isOpen: Bool = true, _ field: PhoneField) -> some View {
        #if os(visionOS)
        modifier(PhoneFieldOffer(text: text, isOpen: isOpen, field: field))
        #else
        self
        #endif
    }
}

#if os(visionOS)
private struct PhoneFieldOffer: ViewModifier {
    @Binding var text: String
    let isOpen: Bool
    let field: PhoneField

    @Environment(Entrance.self) private var entrance
    @State private var id = UUID()

    private var typing: PhoneTyping { entrance.phoneTyping }

    func body(content: Content) -> some View {
        content
            .overlay(alignment: .topTrailing) {
                if typing.isWriting(in: id) {
                    Label("From your phone", systemImage: "iphone")
                        .font(.caption)
                        .padding(.horizontal, 12)
                        .padding(.vertical, 6)
                        .glassBackgroundEffect(in: .capsule)
                        .offset(y: -36)
                        .allowsHitTesting(false)
                }
            }
            .animation(.default, value: typing.isWriting(in: id))
            .onChange(of: isOpen, initial: true) { _, isOpen in isOpen ? offer() : typing.take(back: id) }
            .onChange(of: field.receiver) { if isOpen { offer() } }
            .onChange(of: text) { typing.look() }
            .onDisappear { typing.take(back: id) }
    }

    private func offer() {
        typing.offer(field, id: id, text: $text)
    }
}
#endif
