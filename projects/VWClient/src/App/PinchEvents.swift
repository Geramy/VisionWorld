import Spatial
import SwiftUI

extension VWClientEngine {
    /// Passes on what the hands do. Swift is the only language that gets to hear it.
    func take(_ events: SpatialEventCollection) {
        for event in events where event.kind != .touch {
            let position = event.inputDevicePose?.pose3D.position ?? event.location3D
            pinch(
                Int64(event.id.hashValue), hand: event.chirality.hand, isHeld: event.phase == .active,
                at: simd_float3(position), seconds: event.timestamp)
        }
    }
}

extension Chirality? {
    fileprivate var hand: VWHand {
        switch self {
        case .left: .left
        case .right: .right
        default: .unknown
        }
    }
}
