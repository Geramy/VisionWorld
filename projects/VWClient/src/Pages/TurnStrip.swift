import SwiftUI

/// A place to drag left and right, which turns something as if one had hold of it.
struct TurnStrip: View {
    /// In radians, to the right.
    let turn: (Float) -> Void

    @State private var last: CGFloat = 0
    /// Half around for a drag across the strip.
    private let radiansPerPoint: Float = .pi / 400

    var body: some View {
        Label("\(DeviceWords.drag) here to turn your figure", systemImage: "arrow.left.and.right")
            .foregroundStyle(.secondary)
            .frame(maxWidth: .infinity, minHeight: 44)
            .contentShape(.rect)
            .lightsUpWhenMeant()
            .gesture(
                DragGesture(minimumDistance: 2)
                    .onChanged { drag in
                        turn(Float(drag.translation.width - last) * radiansPerPoint)
                        last = drag.translation.width
                    }
                    .onEnded { _ in last = 0 })
            .accessibilityAdjustableAction { turn($0 == .increment ? .pi / 4 : -.pi / 4) }
    }
}
