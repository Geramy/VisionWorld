import CompositorServices
import SwiftUI

@main
struct VisionWorldApp: App {
    static let worldSpace = "World"
    static let serverAddressKey = "ServerAddress"

    private let engine = VWClientEngine()

    var body: some Scene {
        WindowGroup {
            EntranceView(engine: engine)
        }
        .windowResizability(.contentSize)

        ImmersiveSpace(id: Self.worldSpace) {
            CompositorLayer(configuration: WorldLayerConfiguration()) { layerRenderer in
                layerRenderer.onSpatialEvent = engine.take
                let address = UserDefaults.standard.string(forKey: Self.serverAddressKey) ?? ""
                let thread = Thread { engine.run(in: layerRenderer, serverAddress: address) }
                thread.name = "World"
                thread.qualityOfService = .userInteractive
                thread.start()
            }
        }
        .immersionStyle(selection: .constant(.full), in: .full)
        // The player's own hands, always in front of the world.
        .upperLimbVisibility(.visible)
    }
}
