import SwiftUI

extension MenuPage {
    static let claim = MenuPage(
        "claim", title: "Claim this land", symbol: "flag", isOnlyInWorld: true, isListed: false
    ) {
        CityNamePage(
            page: "claim", action: "Claim this land", symbol: "flag",
            footer: "Everyone sees this name. The land is one kilometre long and wide.")
    }

    static let rename = MenuPage(
        "rename", title: "Rename the city", symbol: "pencil", isOnlyInWorld: true, isListed: false
    ) {
        CityNamePage(
            page: "rename", action: "Rename the city", symbol: "pencil",
            footer: "Everyone sees this name.")
    }
}

/// Asks what a city is called, or will be.
private struct CityNamePage: View {
    let page: String
    let action: LocalizedStringKey
    let symbol: String
    let footer: LocalizedStringKey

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
                    .onSubmit(finish)
                    .phoneMayType(into: $name, PhoneField(label: "Name of your city", button: .done, press: finish))
            } footer: {
                Text(footer)
            }
            Button(action, systemImage: symbol, action: finish)
                .controllerMenuAction("finish", activate: finish)
                .disabled(typed.isEmpty)
        }
        .controllerMenuNavigation(entrance.menu, page: page, rows: ["finish"])
        .onAppear { isTyping = true }
    }

    private func finish() {
        guard !typed.isEmpty else { return }
        entrance.engine.nameCity(typed)
        entrance.closeMenu()
    }
}
