import SwiftUI

struct MenuRow: View {
    let title: LocalizedStringResource
    let symbol: String

    var body: some View {
        Label {
            Text(title)
        } icon: {
            Image(systemName: symbol)
                .foregroundStyle(.secondary)
        }
        .frame(maxWidth: .infinity, minHeight: 44, alignment: .leading)
        .contentShape(.rect)
    }
}

private struct PushMenuPageKey: EnvironmentKey {
    static let defaultValue: (@MainActor (String) -> Void)? = nil
}

extension EnvironmentValues {
    var pushMenuPage: (@MainActor (String) -> Void)? {
        get { self[PushMenuPageKey.self] }
        set { self[PushMenuPageKey.self] = newValue }
    }
}

/// Navigates to a menu page inside either a NavigationStack (iOS/visionOS/sheets)
/// or macOS's self-contained floating side panel.
struct MenuLink: View {
    let page: MenuPage
    @Environment(\.pushMenuPage) private var pushMenuPage

    var body: some View {
        if let pushMenuPage {
            Button { pushMenuPage(page.id) } label: {
                HStack {
                    MenuRow(title: page.title, symbol: page.symbol)
                    Image(systemName: "chevron.right")
                        .font(.caption.weight(.semibold))
                        .foregroundStyle(.tertiary)
                }
                .contentShape(.rect)
            }
            .buttonStyle(.plain)
        } else {
            NavigationLink(value: page.id) {
                MenuRow(title: page.title, symbol: page.symbol)
            }
        }
    }
}

struct LemonBotMenu: View {
    let engine: VWWorldEngine
    let close: () -> Void

    var body: some View {
        if engine.isConnected {
            Button {
                VWRequestLemonBot(engine, true)
                close()
            } label: {
                MenuRow(title: "Spawn Lemon Bot", symbol: "plus.circle")
            }
            Button {
                VWRequestLemonBot(engine, false)
                close()
            } label: {
                MenuRow(title: "Dismiss Lemon Bot", symbol: "minus.circle")
            }
        }
    }
}
