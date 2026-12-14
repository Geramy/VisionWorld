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
            MenuHome(entrance: entrance)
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
}
