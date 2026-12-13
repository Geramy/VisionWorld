import CompositorServices
import SwiftUI

@main
struct VisionWorldApp: App {
    @State private var entrance = Entrance()

    var body: some Scene {
        // The system may connect windows from earlier launches at any time. A Window
        // would crash on the second one, so the entrance closes spare ones itself.
        WindowGroup(id: WindowCare.group) {
            AppWindow(entrance: entrance)
        }
        .windowResizability(.contentSize)
        .restorationBehavior(.disabled)

        ImmersiveSpace(id: Entrance.worldSpace) {
            CompositorLayer(configuration: WorldLayerConfiguration()) { layerRenderer in
                let entrance = entrance
                let engine = entrance.engine
                let visit = entrance.visit
                layerRenderer.onSpatialEvent = engine.take
                let thread = Thread {
                    let hasDrawn = engine.run(in: layerRenderer)
                    DispatchQueue.main.async { entrance.worldClosed(visit: visit, afterDrawing: hasDrawn) }
                }
                thread.name = "World"
                // The system gives only 512 KB, which one careless object can fill.
                thread.stackSize = 4 * 1024 * 1024
                thread.qualityOfService = .userInteractive
                thread.start()
            }
            .onWorldRecenter { phase in
                if phase == .ended {
                    entrance.engine.setMyHeight()
                }
            }
        }
        .immersionStyle(selection: .constant(.full), in: .full)
        // The player's own hands, always in front of the world, unless those of the avatar
        // stand for them.
        .upperLimbVisibility(entrance.wearsHands ? .hidden : .visible)
        .restorationBehavior(.disabled)
    }
}
