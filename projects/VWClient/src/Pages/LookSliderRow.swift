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
        VStack(spacing: 0) {
            HStack {
                end(slider.low)
                Spacer()
                Text(LocalizedStringKey(slider.title))
                Spacer()
                end(slider.high)
            }
            Slider(value: amount, in: slider.lowest...1) {
                Text(LocalizedStringKey(slider.title))
            } onEditingChanged: { isHeld in
                isDragging = isHeld
                if !isHeld { slide(slider.amount, false) }
            }
            .labelsHidden()
        }
        .controllerMenuAction("slider-\(slider.number)", adjust: { change(by: Float($0) * 0.1) }) { change(by: 0.1) }
    }

    private func change(by step: Float) {
        amount.wrappedValue = min(max(slider.amount + step, slider.lowest), 1)
    }

    private func end(_ words: String) -> some View {
        Text(LocalizedStringKey(words)).font(.caption).foregroundStyle(.secondary)
    }

    private var amount: Binding<Float> {
        Binding {
            slider.amount
        } set: { amount in
            slide(abs(amount) < Self.middle ? 0 : amount, isDragging)
        }
    }
}
