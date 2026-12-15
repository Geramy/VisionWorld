import SwiftUI

/// The menu in the world, as a self-contained floating card at the side that leaves the world in sight.
struct ScreenMenu: View {
    @Bindable private var menu: WorldMenu
    private let entrance: Entrance

    init(entrance: Entrance) {
        self.entrance = entrance
        menu = entrance.menu
    }

    var body: some View {
        content
            .environment(entrance)
            .frame(maxWidth: 400, maxHeight: .infinity)
            .background {
                RoundedRectangle(cornerRadius: 24, style: .continuous)
                    .fill(.ultraThickMaterial)
                    .overlay(
                        RoundedRectangle(cornerRadius: 24, style: .continuous)
                            .fill(Color(white: 0.08).opacity(0.68))
                    )
            }
            .clipShape(.rect(cornerRadius: 24))
            .overlay(
                RoundedRectangle(cornerRadius: 24, style: .continuous)
                    .strokeBorder(.white.opacity(0.14), lineWidth: 1)
            )
            .shadow(color: .black.opacity(0.45), radius: 24, y: 8)
            .padding(12)
    }

    @ViewBuilder
    private var content: some View {
        #if os(macOS)
        let page = menu.pages.last.flatMap(MenuPages.page)
        let usesConversationHeader = page?.id == MenuPage.chat.id && menu.conversation != nil
        VStack(spacing: 0) {
            if !usesConversationHeader {
                macHeader(title: page.map { Text($0.title) } ?? Text("Nexus Vision World"),
                          canGoBack: !menu.pages.isEmpty)
                Divider()
            }
            Group {
                if let page {
                    page.content()
                        .formStyle(.grouped)
                        .scrollContentBackground(.hidden)
                        .id(page.id)
                } else {
                    MenuHome(entrance: entrance)
                }
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity)
        }
        .environment(\.pushMenuPage) { id in
            menu.pages.append(id)
        }
        #else
        NavigationStack(path: $menu.pages) {
            MenuHome(entrance: entrance)
                .navigationDestination(for: String.self) { id in
                    if let page = MenuPages.page(id) {
                        page.titled
                            .formStyle(.grouped)
                            .scrollContentBackground(.hidden)
                            .toolbarTitleDisplayMode(.inline)
                    }
                }
        }
        .scrollContentBackground(.hidden)
        #endif
    }

    #if os(macOS)
    private func macHeader(title: Text, canGoBack: Bool) -> some View {
        HStack(spacing: 10) {
            if canGoBack {
                Button {
                    if !menu.pages.isEmpty { menu.pages.removeLast() }
                } label: {
                    Image(systemName: "chevron.left")
                        .font(.body.weight(.semibold))
                        .frame(width: 28, height: 28)
                        .background(.white.opacity(0.08), in: .circle)
                }
                .buttonStyle(.plain)
                .help("Back")
                .accessibilityLabel("Back")
            }
            title
                .font(.headline)
                .lineLimit(1)
            Spacer()
            Button { entrance.closeMenu() } label: {
                Image(systemName: "xmark")
                    .font(.caption.weight(.bold))
                    .foregroundStyle(.secondary)
                    .frame(width: 26, height: 26)
                    .background(.white.opacity(0.08), in: .circle)
            }
            .buttonStyle(.plain)
            .help("Close menu")
            .accessibilityLabel("Close menu")
        }
        .padding(.horizontal, 16)
        .padding(.vertical, 12)
    }
    #endif
}
