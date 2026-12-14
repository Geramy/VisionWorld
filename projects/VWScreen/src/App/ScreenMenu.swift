import SwiftUI

/// The menu in the world, as a sheet at the side that leaves the world in sight.
struct ScreenMenu: View {
    @Bindable private var menu: WorldMenu
    private let entrance: Entrance

    init(entrance: Entrance) {
        self.entrance = entrance
        menu = entrance.menu
    }

    var body: some View {
        NavigationStack(path: $menu.pages) {
            first
                .navigationDestination(for: String.self) { id in
                    if let page = MenuPages.page(id) {
                        page.titled.formStyle(.grouped)
                    }
                }
        }
        .environment(entrance)
        .frame(maxWidth: 400)
        .clipShape(.rect(cornerRadius: 24))
        .shadow(radius: 24)
        .padding(12)
    }

    private var first: some View {
        List {
            if let trouble = entrance.trouble {
                Label(LocalizedStringKey(trouble), systemImage: "wifi.exclamationmark")
            }
            Section {
                Button { entrance.closeMenu() } label: {
                    MenuRow(title: "Back to the world", symbol: "mountain.2")
                }
                LemonBotMenu(engine: entrance.engine, close: entrance.closeMenu)
                ForEach(MenuPages.listed) { page in
                    NavigationLink(value: page.id) {
                        MenuRow(title: page.title, symbol: page.symbol)
                    }
                }
            }
            Section {
                Button { entrance.leave() } label: {
                    MenuRow(title: "Leave", symbol: "rectangle.portrait.and.arrow.right")
                }
            }
        }
        .buttonStyle(.plain)
        .navigationTitle("Nexus Vision World")
    }
}
