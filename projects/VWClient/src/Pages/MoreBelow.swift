import SwiftUI

extension View {
    /// Fades the lower edge of a page that scrolls, with an arrow, while it goes on below.
    func showsWhenThereIsMore() -> some View { modifier(MoreBelow()) }
}

private struct MoreBelow: ViewModifier {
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
                            colors: [.clear, .black.opacity(0.85)], startPoint: .top,
                            endPoint: .center))
                        .allowsHitTesting(false)
                        .accessibilityHidden(true)
                }
            }
            .animation(.default, value: isMore)
    }
}
