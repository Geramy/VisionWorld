import SwiftUI

/// What pages call the player's device, and what the player does on it.
enum DeviceWords {
    #if os(visionOS)
    static let name = "headset"
    static let askAboutSomeone = "Look at someone, pinch and hold still"
    static let drag = "Pinch and drag"
    #elseif os(macOS)
    static let name = "Mac"
    static let askAboutSomeone = "Right click someone"
    static let drag = "Drag"
    #else
    /// "iPhone" or "iPad".
    @MainActor static let name = UIDevice.current.localizedModel
    static let askAboutSomeone = "Hold a finger on someone"
    static let drag = "Drag"
    #endif
}

extension View {
    /// Lights up where the eyes look. A Mac shows a pointer instead.
    func lightsUpWhenMeant() -> some View {
        #if os(macOS)
        self
        #else
        hoverEffect()
        #endif
    }

    func lightsUpWhenMeant(in shape: some Shape) -> some View {
        #if os(macOS)
        self
        #else
        contentShape(.hoverEffect, shape).lightsUpWhenMeant()
        #endif
    }

    /// For what a sheet shows. On a Mac a sheet is only as large as that asks for.
    func fitsASheet() -> some View {
        #if os(macOS)
        frame(minWidth: 420, minHeight: 380)
        #else
        navigationBarTitleDisplayMode(.inline)
        #endif
    }
}
