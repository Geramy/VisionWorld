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
                        .toolbar { Button("Done") { isOpen = false } }
                }
                .environment(entrance)
                #if os(macOS)
                .frame(width: 460, height: 560)
                #endif
            }
    }
}
