import SwiftUI

/// The welcome over the sky, on a flat screen.
struct ScreenWelcome: View {
    let entrance: Entrance
    let enter: () -> Void

    var body: some View {
        ZStack {
            Backdrop()
            Welcome(enter: enter)
                .frame(maxWidth: 1000, maxHeight: 1200)
        }
        .foregroundStyle(.white)
        .environment(entrance)
    }
}
