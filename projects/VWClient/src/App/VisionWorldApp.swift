import CompositorServices
import GameController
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

        WindowGroup(id: GrownRowCare.group) {
            GrownRowVolume(care: entrance.grownRow, press: entrance.pressMenu)
                .volumeBaseplateVisibility(.hidden)
                .persistentSystemOverlays(.hidden)
                .handlesGameControllerEvents(matching: .gamepad)
        }
        .windowStyle(.volumetric)
        .defaultSize(GrownRowCare.metres, in: .meters)
        .defaultWindowPlacement { _, _ in WindowPlacement(.utilityPanel) }
        .defaultLaunchBehavior(.suppressed)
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
