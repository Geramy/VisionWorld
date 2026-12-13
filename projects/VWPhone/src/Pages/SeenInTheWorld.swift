import SwiftUI

/// The headset itself shows its owner's iPhone in the world, once they let it unlock the phone.
struct SeenInTheWorld: View {
    /// No iPad can do that.
    static var isPossible: Bool { UIDevice.current.userInterfaceIdiom == .phone }

    var body: some View {
        Text("To see this iPhone in your hand while you are in the world, open Settings, then Face ID & Passcode, and turn on your Apple Vision Pro under \u{201C}Unlock with Nearby Devices\u{201D}.")
    }
}
