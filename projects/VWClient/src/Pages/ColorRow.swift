import SwiftUI

/// A few colors, each 0xRRGGBB, of which one is chosen.
struct ColorRow: View {
    let colors: [UInt32]
    let chosen: UInt32
    let choose: (UInt32) -> Void

    var body: some View {
        // Far enough apart for eyes to tell which one is meant.
        LazyVGrid(columns: [GridItem(.adaptive(minimum: 44), spacing: 16)], spacing: 16) {
            ForEach(colors, id: \.self) { color in
                Button {
                    choose(color)
                } label: {
                    Circle()
                        .fill(Color(color))
                        .frame(width: 40, height: 40)
                        .overlay { Circle().strokeBorder(.white, lineWidth: color == chosen ? 4 : 0) }
                        .frame(width: 44, height: 44)
                }
                .buttonStyle(.plain)
                .buttonBorderShape(.circle)
                .accessibilityLabel(Text("Color"))
                .accessibilityAddTraits(color == chosen ? .isSelected : [])
            }
        }
        .padding(.vertical, 8)
    }
}

private extension Color {
    init(_ color: UInt32) {
        self.init(
            red: Double(color >> 16 & 0xFF) / 255, green: Double(color >> 8 & 0xFF) / 255,
            blue: Double(color & 0xFF) / 255)
    }
}
