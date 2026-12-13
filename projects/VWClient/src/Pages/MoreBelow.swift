import SwiftUI

extension View {
    /// Fades the lower edge of a page that scrolls, with an arrow, while it goes on below.
    /// Without `darkens` there is only the arrow, for a page that the room shines through.
    func showsWhenThereIsMore(darkens: Bool = true) -> some View { modifier(MoreBelow(darkens: darkens)) }
}

private struct MoreBelow: ViewModifier {
    let darkens: Bool
    @State private var isMore = false

    func body(content: Content) -> some View {
        content
            .onScrollGeometryChange(for: Bool.self) { page in
                page.visibleRect.maxY < page.contentSize.height - 12
            } action: { _, isNowMore in
                isMore = isNowMore
            }
            .overlay(alignment: .bottom) {
                if isMore {
                    Image(systemName: "chevron.compact.down")
                        .font(.largeTitle)
                        .frame(maxWidth: .infinity, minHeight: 84, alignment: .bottom)
                        .padding(.bottom, 8)
                        .background(LinearGradient(
                            colors: [.clear, .black.opacity(darkens ? 0.85 : 0)], startPoint: .top,
                            endPoint: .center))
                        .allowsHitTesting(false)
                        .accessibilityHidden(true)
                }
            }
            .animation(.default, value: isMore)
    }
}
