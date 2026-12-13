import SwiftUI

@main
struct VisionWorldPhoneApp: App {
    @State private var mode = ModeModel()
    @State private var entrance = Entrance()

    var body: some Scene {
        WindowGroup {
            PhoneWindow(entrance: entrance, mode: mode)
        }
    }
}
