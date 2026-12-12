import CompositorServices
import SwiftUI

@main
struct VisionWorldApp: App {
    @State private var entrance = Entrance()

    var body: some Scene {
        // One window, always new. Restored ones would each try to enter.
        Window("Vision World", id: "Entrance") {
            EntranceView(entrance: entrance)
        }
        .windowResizability(.contentSize)
        .restorationBehavior(.disabled)

        ImmersiveSpace(id: Entrance.worldSpace) {
            CompositorLayer(configuration: WorldLayerConfiguration()) { layerRenderer in
                let entrance = entrance
                let engine = entrance.engine
                layerRenderer.onSpatialEvent = engine.take
                let thread = Thread {
                    let hasDrawn = engine.run(in: layerRenderer)
                    DispatchQueue.main.async { entrance.worldClosed(afterDrawing: hasDrawn) }
                }
                thread.name = "World"
                thread.qualityOfService = .userInteractive
                thread.start()
            }
        }
        .immersionStyle(selection: .constant(.full), in: .full)
        // The player's own hands, always in front of the world.
        .upperLimbVisibility(.visible)
        .restorationBehavior(.disabled)
    }
}
