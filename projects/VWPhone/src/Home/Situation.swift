import SwiftUI

/// What the phone is doing, in one picture and two lines.
struct Situation: View {
    let symbol: String
    let title: LocalizedStringKey
    let detail: LocalizedStringKey

    var body: some View {
        VStack(spacing: 12) {
            Image(systemName: symbol).font(.system(size: 64)).accessibilityHidden(true)
            Text(title).font(.title2.weight(.semibold))
            Text(detail).font(.body).opacity(0.85)
        }
        .multilineTextAlignment(.center)
        .accessibilityElement(children: .combine)
    }
}
