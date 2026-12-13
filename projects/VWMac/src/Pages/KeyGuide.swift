import SwiftUI

/// How to move on a Mac, in one glance.
struct KeyGuide: View {
    var body: some View {
        Grid(alignment: .leading, horizontalSpacing: 20, verticalSpacing: 6) {
            row("W A S D", "Walk, with Shift to run")
            row("Space", "Jump")
            row("Drag", "Look around, or press C to look with the mouse alone")
            row("Right click", "See what you can do there")
            row("Esc", "Menu")
        }
        .font(.callout)
    }

    private func row(_ key: LocalizedStringKey, _ use: LocalizedStringKey) -> some View {
        GridRow {
            Text(key).bold()
            Text(use).opacity(0.85)
        }
    }
}
