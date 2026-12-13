import CompositorServices
import SwiftUI

struct WorldLayerConfiguration: CompositorLayerConfiguration {
    func makeConfiguration(
        capabilities: LayerRenderer.Capabilities,
        configuration: inout LayerRenderer.Configuration
    ) {
        configuration.colorFormat = .bgra8Unorm_srgb
        #if targetEnvironment(simulator)
        // It cannot keep a GroundMask apart from the depth.
        configuration.depthFormat = .depth32Float_stencil8
        #else
        configuration.depthFormat = .depth32Float
        #endif
        configuration.isFoveationEnabled = capabilities.supportsFoveation

        // Lets the headset light up what the player looks at.
        if let format = capabilities.supportedTrackingAreasFormats.first,
            UserDefaults.standard.object(forKey: "GazeHighlight") as? String != "NO" {
            configuration.trackingAreasFormat = format
            configuration.trackingAreasUsage = [.renderTarget, .shaderRead]
        }

        // Both eyes in one pass on a headset. The simulator draws a single view.
        let options: LayerRenderer.Capabilities.SupportedLayoutsOptions =
            capabilities.supportsFoveation ? [.foveationEnabled] : []
        let layouts = capabilities.supportedLayouts(options: options)
        configuration.layout = layouts.contains(.layered) ? .layered : .dedicated
    }
}
