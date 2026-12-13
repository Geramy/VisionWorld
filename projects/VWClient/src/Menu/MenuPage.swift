import SwiftUI

/// A page that can be opened from the menu. Each has a file of its own in Pages,
/// and is listed in MenuPages.
@MainActor
struct MenuPage: Identifiable {
    /// Never shown. Others use it to point to the page.
    let id: String
    let title: LocalizedStringResource
    /// The name of an SF Symbol.
    let symbol: String
    /// Whether it makes sense only in the world. The others are also at the entrance.
    let isOnlyInWorld: Bool
    /// Others are opened by what the player does in the world.
    let isListed: Bool
    /// Whether its content sets the title, which then changes with what it shows.
    let hasOwnTitle: Bool
    let content: () -> AnyView

    init(
        _ id: String, title: LocalizedStringResource, symbol: String, isOnlyInWorld: Bool = false,
        isListed: Bool = true, hasOwnTitle: Bool = false,
        @ViewBuilder content: @escaping () -> some View
    ) {
        self.id = id
        self.title = title
        self.symbol = symbol
        self.isOnlyInWorld = isOnlyInWorld
        self.isListed = isListed
        self.hasOwnTitle = hasOwnTitle
        self.content = { AnyView(content()) }
    }

    @ViewBuilder
    var titled: some View {
        if hasOwnTitle {
            content()
        } else {
            content().navigationTitle(Text(title))
        }
    }
}
