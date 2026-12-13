import SwiftUI

/// Asks what others should read above the player's head. The other apps have their own.
struct NameField: View {
    @AppStorage("DisplayName") private var displayName = ""
    @FocusState private var isNaming: Bool

    var body: some View {
        TextField("Your name, which others see", text: $displayName)
            .textFieldStyle(.roundedBorder)
            .textContentType(.nickname)
            .autocorrectionDisabled()
            .submitLabel(.done)
            .focused($isNaming)
            .onChange(of: isNaming, initial: true) { _, isTyping in
                if !isTyping { showTheNameOthersSee() }
            }
            .onDisappear { showTheNameOthersSee() }
    }

    /// Not while they type, as the space before the next word would go.
    private func showTheNameOthersSee() {
        guard !displayName.isEmpty else { return }
        displayName = VWClientEngine.nameOthersSee(for: displayName)
    }
}
