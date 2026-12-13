import SwiftUI

/// Says that others can read along, in a world where they can.
struct OpenWorldWarning: View {
    var body: some View {
        if let warning = VWOpenWorld.warning {
            Label(warning, systemImage: "exclamationmark.triangle")
                .font(.callout)
                .multilineTextAlignment(.leading)
                .padding(8)
        }
    }
}
