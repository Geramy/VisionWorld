import SwiftUI

extension MenuPage {
    static let about = MenuPage("about", title: "About", symbol: "info.circle") { AboutPage() }
}

/// Which version this is, and where to read what cannot stand in the app.
private struct AboutPage: View {
    private static let documents = "https://github.com/Geramy/VisionWorld/blob/main/docs/"

    @Environment(\.openURL) private var openURL
    @Environment(Entrance.self) private var entrance

    var body: some View {
        Form {
            Section {
                LabeledContent("Version", value: version)
            }
            Section {
                link("Privacy", symbol: "hand.raised", to: "Privacy.md")
                link("Help", symbol: "questionmark.circle", to: "Support.md")
            } footer: {
                // The system closes the world when another app comes to the front.
                Text(
                    entrance.stage == .inside
                        ? "These pages open in Safari, and you leave the world."
                        : "These pages open in Safari.")
            }
            Section {
                NavigationLink(value: MenuPage.notices.id) {
                    MenuRow(title: MenuPage.notices.title, symbol: MenuPage.notices.symbol)
                }
                .controllerMenuAction(MenuPage.notices.id) { entrance.menu.pages.append(MenuPage.notices.id) }
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.about.id,
                                  rows: ["Privacy.md", "Support.md", MenuPage.notices.id])
    }

    private var version: String {
        let info = Bundle.main.infoDictionary ?? [:]
        let number = info["CFBundleShortVersionString"] as? String ?? ""
        let build = info["CFBundleVersion"] as? String ?? ""
        return "\(number) (\(build))"
    }

    @ViewBuilder
    private func link(
        _ title: LocalizedStringResource, symbol: String, to document: String
    ) -> some View {
        if let address = URL(string: Self.documents + document) {
            Link(destination: address) { MenuRow(title: title, symbol: symbol) }
                .controllerMenuAction(document) { openURL(address) }
        }
    }
}
