import CompositorServices
import SwiftUI

@main
struct VisionWorldApp: App {
    static let worldSpace = "World"

    var body: some Scene {
        WindowGroup {
            EntranceView()
        }
        .windowResizability(.contentSize)

        ImmersiveSpace(id: Self.worldSpace) {
            CompositorLayer(configuration: WorldLayerConfiguration()) { layerRenderer in
                let thread = Thread { vw_client_run(layerRenderer) }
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
