import SwiftUI

/// Moves one thing about the body or face between two ends.
struct LookSliderRow: View {
    /// Near the middle it stays there, as nobody hits it otherwise.
    private static let middle: Float = 0.06

    let slider: VWLookSlider
    /// Gets how far it is now, and whether it is still held.
    let slide: (Float, Bool) -> Void

    @State private var isDragging = false

    var body: some View {
        VStack(alignment: .leading, spacing: 4) {
            Text(LocalizedStringKey(slider.title))
            Slider(value: amount, in: slider.lowest...1) {
                Text(LocalizedStringKey(slider.title))
            } onEditingChanged: { isHeld in
                isDragging = isHeld
                if !isHeld { slide(slider.amount, false) }
            }
            HStack {
                Text(LocalizedStringKey(slider.low))
                Spacer()
                Text(LocalizedStringKey(slider.high))
            }
            .font(.caption)
            .foregroundStyle(.secondary)
        }
        .padding(.vertical, 4)
    }

    private var amount: Binding<Float> {
        Binding {
            slider.amount
        } set: { amount in
            slide(abs(amount) < Self.middle ? 0 : amount, isDragging)
        }
    }
}
