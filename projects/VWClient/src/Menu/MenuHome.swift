import SwiftUI

/// The first page of the menu.
struct MenuHome: View {
    let entrance: Entrance
    @Environment(\.dismissImmersiveSpace) private var dismissImmersiveSpace

    var body: some View {
        List {
            if let trouble = entrance.trouble {
                Label(LocalizedStringKey(trouble), systemImage: "wifi.exclamationmark")
                    .listRowBackground(Color.clear)
            }
            Section {
                Button {
                    entrance.closeMenu()
                } label: {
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
                Button {
                    Task { await entrance.leave(dismissImmersiveSpace) }
                } label: {
                    MenuRow(title: "Leave", symbol: "rectangle.portrait.and.arrow.right")
                }
            }
        }
        .onScrollGeometryChange(for: CGFloat?.self) {
            // Nothing is known before the rows are laid out.
            $0.contentSize.height > 0
                ? $0.contentSize.height + $0.contentInsets.top + $0.contentInsets.bottom : nil
        } action: { _, height in
            entrance.menu.homeHeight = height ?? entrance.menu.homeHeight
        }
        .navigationTitle("Nexus Vision World")
    }
}
