import SwiftUI

extension MenuPage {
    static let claim = MenuPage(
        "claim", title: "Claim this land", symbol: "flag", isOnlyInWorld: true, isListed: false
    ) { ClaimPage() }
}

/// Asks what the new city is called.
private struct ClaimPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var name = ""
    @FocusState private var isTyping: Bool

    private var typed: String { name.trimmingCharacters(in: .whitespacesAndNewlines) }

    var body: some View {
        Form {
            Section {
                TextField("Name of your city", text: $name)
                    .focused($isTyping)
                    .submitLabel(.done)
                    .onSubmit(claim)
            } footer: {
                Text("Everyone sees this name. The land is one kilometre long and wide.")
            }
            Button("Claim this land", systemImage: "flag", action: claim)
                .disabled(typed.isEmpty)
        }
        .onAppear { isTyping = true }
    }

    private func claim() {
        guard !typed.isEmpty else { return }
        entrance.engine.claim(name: typed)
        entrance.closeMenu()
    }
}
