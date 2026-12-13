import SwiftUI

/// The buttons on the backdrop. Glass would take its colour from the sky behind it, and white
/// words on the light end of that are hard to read.
struct HomeButtonStyle: ButtonStyle {
    let isMain: Bool
    @Environment(\.isEnabled) private var isEnabled

    func makeBody(configuration: Configuration) -> some View {
        configuration.label
            .font(.headline)
            .multilineTextAlignment(.center)
            .padding(.horizontal, 20)
            .padding(.vertical, 8)
            .frame(maxWidth: .infinity, minHeight: 52)
            .foregroundStyle(isMain ? Backdrop.night : .white)
            .background(isMain ? Color.white : Backdrop.panel, in: .capsule)
            .overlay { Capsule().strokeBorder(.white.opacity(isMain ? 0 : 0.35)) }
            .contentShape(.capsule)
            .lightsUpWhenMeant(in: .capsule)
            .opacity(!isEnabled ? 0.5 : configuration.isPressed ? 0.7 : 1)
    }
}

/// The same for a single symbol.
struct HomeRoundButtonStyle: ButtonStyle {
    func makeBody(configuration: Configuration) -> some View {
        configuration.label
            .font(.headline)
            .frame(width: 44, height: 44)
            .foregroundStyle(.white)
            .background(Backdrop.panel, in: .circle)
            .overlay { Circle().strokeBorder(.white.opacity(0.35)) }
            .contentShape(.circle)
            .lightsUpWhenMeant(in: .circle)
            .opacity(configuration.isPressed ? 0.7 : 1)
    }
}

extension ButtonStyle where Self == HomeRoundButtonStyle {
    static var homeRound: Self { .init() }
}

extension ButtonStyle where Self == HomeButtonStyle {
    /// What most people want next. One on each page.
    static var homeMain: Self { .init(isMain: true) }
    static var homeSide: Self { .init(isMain: false) }
}
