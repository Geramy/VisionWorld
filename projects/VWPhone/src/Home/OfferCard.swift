import SwiftUI

/// Glasses that this device is not paired with want a phone now.
struct OfferCard: View {
    let pair: () -> Void
    let decline: () -> Void

    var body: some View {
        VStack(spacing: 12) {
            Text("Glasses are nearby").font(.headline)
            Button("Pair with your glasses", systemImage: "vision.pro", action: pair)
                .buttonStyle(.homeMain)
            Button("Not now", action: decline).buttonStyle(.homeSide)
        }
        .padding(16)
        .background(Backdrop.panel, in: .rect(cornerRadius: 32))
    }
}
