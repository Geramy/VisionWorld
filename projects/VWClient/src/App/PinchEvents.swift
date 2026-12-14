import Spatial
import SwiftUI

extension VWClientEngine {
    /// Passes on what the hands do. Swift is the only language that gets to hear it.
    func take(_ events: SpatialEventCollection) {
        for event in events where event.kind != .touch {
            let position = event.inputDevicePose?.pose3D.position ?? event.location3D
            pinch(
                Int64(event.id.hashValue), hand: event.chirality.hand, isHeld: event.phase == .active,
                at: simd_float3(position), lookingFrom: simd_float3(event.selectionRay?.origin ?? .zero),
                along: simd_float3(event.selectionRay?.direction ?? .zero),
                onArea: event.trackingAreaIdentifier.rawValue, seconds: event.timestamp)
        }
    }
}

extension SwiftUI.Chirality? {
    fileprivate var hand: VWHand {
        switch self {
        case .left: .left
        case .right: .right
        default: .unknown
        }
    }
}
