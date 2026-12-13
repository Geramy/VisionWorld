import SwiftUI

/// Asks what others should read above the player's head.
struct NameField: View {
    @AppStorage("DisplayName") private var displayName = ""
    @FocusState private var isNaming: Bool

    var body: some View {
        TextField("Your name, which others see", text: $displayName,
                  prompt: Text("Your name, which others see").foregroundStyle(.white.opacity(0.7)))
            .textFieldStyle(.plain)
            .autocorrectionDisabled()
            .submitLabel(.done)
            .focused($isNaming)
            .onChange(of: isNaming, initial: true) { _, isTyping in
                if !isTyping { showTheNameOthersSee() }
            }
            .onSubmit { isNaming = false }
            .onDisappear { showTheNameOthersSee() }
            .multilineTextAlignment(.center)
            .padding(.horizontal, 16)
            .frame(maxWidth: .infinity, minHeight: 52)
            .background(Backdrop.panel, in: .capsule)
            .overlay { Capsule().strokeBorder(.white.opacity(0.35)) }
    }

    /// Not while they type, as the space before the next word would go.
    private func showTheNameOthersSee() {
        guard !displayName.isEmpty else { return }
        displayName = VWWorldEngine.nameOthersSee(for: displayName)
    }
}
