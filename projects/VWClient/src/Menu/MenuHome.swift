import SwiftUI

/// The first page of the menu.
struct MenuHome: View {
    let entrance: Entrance
    #if os(visionOS)
    @Environment(\.dismissImmersiveSpace) private var dismissImmersiveSpace
    #endif

    private var menu: WorldMenu { entrance.menu }

    var body: some View {
        List {
            if let trouble = entrance.trouble {
                Label(LocalizedStringKey(trouble), systemImage: "wifi.exclamationmark")
                    .listRowBackground(Color.clear)
            }
            Section {
                Button { entrance.closeMenu() } label: {
                    MenuRow(title: "Back to the world", symbol: "mountain.2")
                }
                .controllerMenuAction("back", activate: entrance.closeMenu)
                LemonBotMenu(engine: entrance.engine, close: entrance.closeMenu)
                ForEach(MenuPages.listed) { page in
                    NavigationLink(value: page.id) {
                        MenuRow(title: page.title, symbol: page.symbol)
                    }
                    .controllerMenuAction(page.id) { menu.pages.append(page.id) }
                }
            }
            Section {
                Button(action: leave) {
                    MenuRow(title: "Leave", symbol: "rectangle.portrait.and.arrow.right")
                }
                .controllerMenuAction("leave", activate: leave)
            }
        }
        .controllerMenuNavigation(menu, page: nil, rows: ["back"] + MenuPages.listed.map(\.id) + ["leave"])
        #if os(visionOS)
        .onScrollGeometryChange(for: CGFloat?.self) {
            // Nothing is known before the rows are laid out.
            $0.contentSize.height > 0
                ? $0.contentSize.height + $0.contentInsets.top + $0.contentInsets.bottom : nil
        } action: { _, height in
            menu.homeHeight = height ?? menu.homeHeight
        }
        #else
        .buttonStyle(.plain)
        #endif
        .navigationTitle("Nexus Vision World")
    }

    private func leave() {
        #if os(visionOS)
        Task { await entrance.leave(dismissImmersiveSpace) }
        #else
        entrance.leave()
        #endif
    }
}
