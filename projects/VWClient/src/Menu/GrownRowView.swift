import SwiftUI

/// Trial: the round buttons as docs/Buttons.md describes them, drawn by the system. While the
/// player looks at the row, all of it grows, brightens and rises, and the app never learns of it.
struct GrownRowView: View {
    let buttons: [VWGrownButton]
    /// For a row that hangs a metre away.
    let pointsPerMetre: CGFloat
    let press: @MainActor (String) -> Void

    /// Launch with "-GrownRowRaised YES" to see it without eyes, as in a simulator.
    static let isAlwaysGrown = UserDefaults.standard.bool(forKey: "GrownRowRaised")

    private var bands: RowBands {
        RowBands(places: buttons.map(\.place), pointsPerMetre: pointsPerMetre)
    }

    var body: some View {
        ZStack {
            ForEach(Array(buttons.enumerated()), id: \.element.symbol) { number, button in
                Button {
                    VWClientEngine.log("Pinched a button of the grown row: \(button.symbol)")
                    press(button.page)
                } label: {
                    Image(systemName: button.symbol)
                }
                .buttonStyle(GrownButtonStyle(bands: bands, number: number, count: button.count))
            }
        }
        .frame(width: bands.size.width, height: bands.size.height)
        .contentShape(.hoverEffect, bands.everywhere)
        .hoverEffect { effect, isHovered, _ in
            let isLookedAt = isHovered || Self.isAlwaysGrown
            return effect.animation(isLookedAt ? .easeOut(duration: 0.2) : .easeInOut(duration: 0.25).delay(0.4)) {
                $0.scaleEffect(isLookedAt ? VWGrownRow.growth : 1)
                    .offset(y: isLookedAt ? -bands.rise : 0)
            }
        }
        .hoverEffectGroup()
    }
}

/// Where the buttons are at rest and where while the player looks at them, around the middle of
/// the row at rest. Eyes and pinches count at both, as only the system knows which it is.
private struct RowBands {
    let places: [CGPoint]
    let pointsPerMetre: CGFloat

    /// 4.6 cm at 1.75 m, seen from a metre.
    var radius: CGFloat { 0.046 / 1.75 * pointsPerMetre }
    /// 7 degrees.
    var rise: CGFloat { 0.123 * pointsPerMetre }

    var size: CGSize {
        let far = places.map { abs($0.x) }.max() ?? 0
        let high = places.map { abs($0.y) }.max() ?? 0
        return CGSize(
            width: 2 * VWGrownRow.growth * (far * pointsPerMetre + radius),
            height: 2 * (VWGrownRow.growth * (high * pointsPerMetre + radius) + rise))
    }

    func atRest(_ number: Int) -> CGRect { disc(number, growth: 1, rise: 0) }
    func grown(_ number: Int) -> CGRect { disc(number, growth: VWGrownRow.growth, rise: rise) }

    func both(_ number: Int) -> Path {
        Path {
            $0.addEllipse(in: atRest(number))
            $0.addEllipse(in: grown(number))
        }
    }

    /// Also between them, so that nothing falls back while the eyes follow it up.
    var everywhere: Path {
        guard !places.isEmpty else { return Path() }
        let rest = places.indices.map(atRest).reduce(CGRect.null) { $0.union($1) }
        let grown = places.indices.map(grown).reduce(CGRect.null) { $0.union($1) }
        return Path {
            $0.move(to: CGPoint(x: grown.minX, y: grown.minY))
            $0.addLine(to: CGPoint(x: grown.maxX, y: grown.minY))
            $0.addLine(to: CGPoint(x: grown.maxX, y: grown.maxY))
            $0.addLine(to: CGPoint(x: rest.maxX, y: rest.maxY))
            $0.addLine(to: CGPoint(x: rest.minX, y: rest.maxY))
            $0.addLine(to: CGPoint(x: grown.minX, y: grown.maxY))
            $0.closeSubpath()
        }
    }

    private func disc(_ number: Int, growth: CGFloat, rise: CGFloat) -> CGRect {
        guard places.indices.contains(number) else { return .null }
        let side = 2 * radius * growth
        return CGRect(
            x: size.width / 2 + places[number].x * pointsPerMetre * growth - side / 2,
            y: size.height / 2 + places[number].y * pointsPerMetre * growth - rise - side / 2,
            width: side, height: side)
    }
}

private struct GrownButtonStyle: ButtonStyle {
    let bands: RowBands
    let number: Int
    let count: Int

    private var radius: CGFloat { bands.radius }

    func makeBody(configuration: Configuration) -> some View {
        let place = bands.atRest(number)
        configuration.label
            .font(.system(size: radius, weight: .bold))
            .foregroundStyle(Color(white: 0.98))
            .frame(width: 2 * radius, height: 2 * radius)
            .background(disc(isPressed: configuration.isPressed))
            .overlay { waiting.offset(x: 0.86 * radius, y: -0.86 * radius) }
            .scaleEffect(configuration.isPressed ? 0.88 : 1)
            .position(x: place.midX, y: place.midY)
            .frame(width: bands.size.width, height: bands.size.height)
            .contentShape(bands.both(number))
            .contentShape(.hoverEffect, bands.both(number))
            .hoverEffect(isEnabled: count == 0) { effect, isHovered, _ in
                let isLookedAt = isHovered || GrownRowView.isAlwaysGrown
                return effect.animation(isLookedAt ? .easeOut(duration: 0.2) : .easeInOut(duration: 0.25).delay(0.4)) {
                    $0.opacity(isLookedAt ? 1 : 0.65)
                }
            }
    }

    private func disc(isPressed: Bool) -> some View {
        Circle()
            .fill(isPressed ? Color(red: 0.44, green: 0.46, blue: 0.48) : Color(red: 0.114, green: 0.129, blue: 0.153))
            .overlay(Circle().strokeBorder(Color(white: 0.906), lineWidth: 0.09 * radius))
    }

    @ViewBuilder private var waiting: some View {
        if count > 0 {
            Text(count > 99 ? "99+" : "\(count)")
                .font(.system(size: 0.72 * radius, weight: .bold))
                .foregroundStyle(.white)
                .padding(.horizontal, 0.2 * radius)
                .frame(minWidth: radius, minHeight: radius)
                .background(Capsule().fill(Color(red: 0.93, green: 0.16, blue: 0.18)))
                .fixedSize()
        }
    }
}
