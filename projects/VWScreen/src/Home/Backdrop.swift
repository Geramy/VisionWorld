import SwiftUI

/// The sky of the world, seen from outside.
struct Backdrop: View {
    static let night = Color(red: 0.05, green: 0.16, blue: 0.38)
    /// Under fields, cards and buttons. White words on it are readable everywhere on the sky.
    static let panel = night.opacity(0.6)

    var body: some View {
        LinearGradient(colors: [Self.night, Color(red: 0.22, green: 0.45, blue: 0.68)],
                       startPoint: .top, endPoint: .bottom)
            .ignoresSafeArea()
    }
}
