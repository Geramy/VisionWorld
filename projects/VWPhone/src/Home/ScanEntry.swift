import SwiftUI

/// Where the page for scanning goes.
struct ScanEntry: View {
    let close: () -> Void

    var body: some View {
        ZStack {
            Backdrop()
            VStack(spacing: 24) {
                Situation(symbol: "cube.transparent", title: "Scanning is not here yet",
                          detail: "It comes in one of the next versions.")
                Button("Close", action: close).buttonStyle(.glassProminent)
            }
            .padding(24)
        }
        .foregroundStyle(.white)
        .environment(\.colorScheme, .dark)
    }
}
