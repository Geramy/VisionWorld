import SwiftUI

/// A device that this one is paired with.
struct PairedDeviceRow: View {
    let device: VWPairedDevice
    let remove: () -> Void
    @State private var isAsking = false

    var body: some View {
        LabeledContent {
            Button("Remove", role: .destructive) { isAsking = true }
        } label: {
            Text(device.kind)
            if device.isConnected {
                Text("Connected")
            } else {
                Text("Paired on \(device.pairedAt.formatted(date: .abbreviated, time: .omitted))")
            }
        }
        .alert("Remove this \(device.kind)?", isPresented: $isAsking) {
            Button("Remove", role: .destructive, action: remove)
            Button("Keep", role: .cancel) {}
        } message: {
            Text("The two devices forget each other. You can pair them again.")
        }
    }
}
