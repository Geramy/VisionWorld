import GameController
import SwiftUI

/// What thumbs use: the stick where the left one is, and a button to jump at the right. The
/// rest of the screen belongs to the world.
struct ScreenControls: View {
    let engine: VWScreenEngine
    @State private var hasOtherControls = false
    /// Saved by MapSettings.mm.
    @AppStorage("MapUnfolded") private var isMapUnfolded = false

    var body: some View {
        GeometryReader { screen in
            // Held upright, a phone is only as wide as the row of buttons at the bottom.
            let isNarrow = screen.size.width < 620
            let lift: CGFloat = isNarrow ? 120 : 0
            ZStack(alignment: .bottomTrailing) {
                StickSign(engine: engine, lift: lift)
                    .ignoresSafeArea()
                    .allowsHitTesting(false)
                if !hasOtherControls {
                    JumpButton { engine.jump() }
                        .padding(.trailing, 28)
                        .padding(.bottom, 24 + (isNarrow && isMapUnfolded ? 230 : lift))
                        .animation(.snappy, value: isMapUnfolded)
                }
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .bottomTrailing)
        }
        .task {
            while !Task.isCancelled {
                hasOtherControls = GCKeyboard.coalesced != nil || GCController.current != nil
                try? await Task.sleep(for: .seconds(1))
            }
        }
    }
}

/// Jumps as soon as it is touched.
private struct JumpButton: View {
    let jump: () -> Void
    @State private var isDown = false

    var body: some View {
        Image(systemName: "arrow.up")
            .font(.title.bold())
            .foregroundStyle(.white)
            .frame(width: 68, height: 68)
            .background(.black.opacity(isDown ? 0.6 : 0.35), in: .circle)
            .overlay(Circle().strokeBorder(.white.opacity(0.8), lineWidth: 2))
            .contentShape(.circle)
            .gesture(DragGesture(minimumDistance: 0)
                .onChanged { _ in
                    if !isDown { jump() }
                    isDown = true
                }
                .onEnded { _ in isDown = false })
            .accessibilityElement()
            .accessibilityLabel("Jump")
            .accessibilityAddTraits(.isButton)
            .accessibilityAction { jump() }
    }
}

/// Shows the stick under the thumb, and faintly where one belongs until then.
private struct StickSign: View {
    let engine: VWScreenEngine
    let lift: CGFloat

    var body: some View {
        TimelineView(.animation) { _ in
            Canvas { picture, size in
                let stick = engine.stick
                let middle = stick.isHeld ? stick.middle : CGPoint(x: 110, y: size.height - 120 - lift)
                let knob = stick.isHeld ? stick.knob : middle
                let strength = stick.isHeld ? 0.9 : 0.35
                draw(picture, middle, radius: stick.radius, fill: 0.18, rim: strength)
                draw(picture, knob, radius: stick.radius * 0.42, fill: strength * 0.6, rim: strength)
            }
        }
        .accessibilityHidden(true)
    }

    private func draw(_ picture: GraphicsContext, _ middle: CGPoint, radius: Double, fill: Double, rim: Double) {
        let circle = Path(ellipseIn: CGRect(x: middle.x - radius, y: middle.y - radius, width: 2 * radius, height: 2 * radius))
        picture.fill(circle, with: .color(.black.opacity(fill)))
        picture.stroke(circle, with: .color(.white.opacity(rim)), lineWidth: 2)
    }
}
