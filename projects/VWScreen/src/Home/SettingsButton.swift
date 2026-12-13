import SwiftUI

/// Opens the settings before the player enters the world.
struct SettingsButton: View {
    let entrance: Entrance
    @State private var isOpen = false

    var body: some View {
        Button("Settings", systemImage: MenuPage.settings.symbol) { isOpen = true }
            .sheet(isPresented: $isOpen) {
                NavigationStack {
                    MenuPage.settings.content()
                        .formStyle(.grouped)
                        .navigationTitle(Text(MenuPage.settings.title))
                        .navigationDestination(for: String.self) { id in
                            MenuPages.page(id)?.titled.formStyle(.grouped)
                        }
                        .toolbar { Button("Done") { isOpen = false } }
                }
                .environment(entrance)
                // What the home page gives its own buttons does not belong here.
                .buttonStyle(.automatic)
                .tint(nil)
                .multilineTextAlignment(.leading)
                #if os(macOS)
                .frame(width: 460, height: 560)
                #endif
            }
    }
}
