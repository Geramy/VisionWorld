import SwiftUI

extension View {
    /// Puts a round button into the upper left corner that leads to the main screen.
    func hasWayOut(_ leave: @escaping () -> Void) -> some View {
        overlay(alignment: .topLeading) {
            Button("Main screen", systemImage: "xmark", action: leave)
                .labelStyle(.iconOnly)
                #if os(visionOS)
                .buttonStyle(.bordered)
                .buttonBorderShape(.circle)
                .controlSize(.large)
                #else
                .buttonStyle(.homeRound)
                #endif
                .help("Main screen")
                .keyboardShortcut(.cancelAction)
                .padding(16)
        }
    }
}
