import SwiftUI

/// Tells the player in the world when something is wrong or could not be done. It is no
/// window, so it never takes a pinch and comes along when the head turns.
@MainActor
final class TroubleSign {
    /// So that text is as large as in a window at the same distance.
    private static let metresPerPoint = 1.5 / 1360
    private static let pixelsPerPoint = 2.0

    private let engine: VWWorldEngine
    private var text: String?

    init(engine: VWWorldEngine) {
        self.engine = engine
    }

    /// Call it a few times a second. Nil when all is well.
    func show(_ newText: String?, symbol: String, privateMessage: Bool = false) {
        guard newText != text else { return }
        text = newText
        guard let text else {
            engine.showSign(nil, metresWide: 0)
            return
        }
        if !privateMessage { VWWorldEngine.log("Telling the player: \(text)") }
        let renderer = ImageRenderer(
            content: TroubleSignView(text: text, symbol: symbol).environment(\.dynamicTypeSize, textSize))
        renderer.scale = Self.pixelsPerPoint
        renderer.proposedSize = .init(width: TroubleSignView.widest, height: nil)
        let picture = renderer.cgImage
        let points = Double(picture?.width ?? 0) / Self.pixelsPerPoint
        engine.showSign(picture, metresWide: Float(points * Self.metresPerPoint))
        if !privateMessage { AccessibilityNotification.Announcement(text).post() }
    }

    private var textSize: DynamicTypeSize {
        #if os(macOS)
            .large
        #else
            DynamicTypeSize(UIApplication.shared.preferredContentSizeCategory) ?? .large
        #endif
    }
}

private struct TroubleSignView: View {
    let text: String
    let symbol: String

    /// On a phone there is the stick beside it.
    static var widest: CGFloat {
        #if os(iOS)
            UIDevice.current.userInterfaceIdiom == .phone ? 300 : 440
        #else
            440
        #endif
    }

    var body: some View {
        Label(LocalizedStringKey(text), systemImage: symbol)
            .font(.headline)
            .foregroundStyle(.white)
            .multilineTextAlignment(.leading)
            .padding(.horizontal, 24)
            .padding(.vertical, 16)
            .background(.black.opacity(0.65), in: .rect(cornerRadius: 28))
            .frame(maxWidth: Self.widest)
            .fixedSize(horizontal: false, vertical: true)
    }
}
