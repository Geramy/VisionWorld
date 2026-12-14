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

struct LemonBotMenu: View {
    let engine: VWWorldEngine
    let close: () -> Void

    var body: some View {
        if engine.isConnected {
            Button {
                engine.requestLemonBot(spawn: true)
                close()
            } label: {
                MenuRow(title: "Spawn Lemon Bot", symbol: "plus.circle")
            }
            Button {
                engine.requestLemonBot(spawn: false)
                close()
            } label: {
                MenuRow(title: "Dismiss Lemon Bot", symbol: "minus.circle")
            }
        }
    }
}
