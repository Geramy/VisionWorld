import SwiftUI

extension MenuPage {
    static let graphics = MenuPage("graphics", title: "Graphics", symbol: "slider.horizontal.3", isListed: false) {
        GraphicsPage()
    }
}

/// How finely the world is drawn on this device. Changes are seen at once.
private struct GraphicsPage: View {
    @Environment(Entrance.self) private var entrance
    @AppStorage("GraphicsOwn") private var isOwn = false

    var body: some View {
        Form {
            Section {
                Toggle("Automatic", isOn: Binding { !isOwn } set: { isOwn = !$0 })
            } footer: {
                Text("The app chooses what runs smoothly on this \(DeviceWords.name). Switch it off to choose yourself. Your choice stays on this \(DeviceWords.name).")
            }
            if isOwn {
                if entrance.stage == .inside {
                    LatePicturesSection()
                }
                ForEach(GraphicsWords.all) { GraphicsSliderSection(words: $0) }
            }
        }
    }
}

/// Offers less when the device cannot keep up.
private struct LatePicturesSection: View {
    var body: some View {
        TimelineView(.periodic(from: .now, by: 1)) { _ in
            if VWGraphics.picturesComeLate {
                Section {
                    Button("Go one step lower") { VWGraphics.goOneStepLower() }
                } footer: {
                    Text("Your choice is more than this \(DeviceWords.name) can draw in time here, so pictures come late.")
                }
            }
        }
    }
}
