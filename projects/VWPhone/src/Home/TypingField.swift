import SwiftUI

/// Where the person writes for their glasses. The keyboard learns no words from it: they may be
/// meant for one friend only.
struct TypingField: View {
    @Binding var text: String
    let prompt: LocalizedStringKey
    let hasManyLines: Bool
    let finish: () -> Void

    var body: some View {
        TextField("", text: $text, prompt: Text(prompt).foregroundStyle(.white.opacity(0.7)),
                  axis: hasManyLines ? .vertical : .horizontal)
            .lineLimit(hasManyLines ? 2...8 : 1...1)
            .multilineTextAlignment(.leading)
            .textFieldStyle(.plain)
            .autocorrectionDisabled()
            .onSubmit(finish)
            .padding(.horizontal, 20)
            .padding(.vertical, 12)
            .frame(minHeight: 52)
            .background(Backdrop.panel, in: .rect(cornerRadius: 26))
            .overlay { RoundedRectangle(cornerRadius: 26).strokeBorder(.white.opacity(0.35)) }
            .tint(.white)
    }
}
