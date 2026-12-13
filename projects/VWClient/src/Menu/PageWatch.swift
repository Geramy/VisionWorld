import SwiftUI

/// Tells the entrance where the window with a page hangs while the player is in the world.
struct PageWatch: ViewModifier {
    let entrance: Entrance

    func body(content: Content) -> some View {
        content.background {
            PageUseView(use: entrance.pageUse)
            GeometryReader3D { space in
                Color.clear.task {
                    while !Task.isCancelled {
                        try? await Task.sleep(for: .milliseconds(100))
                        entrance.pageHangs(at: middle(of: space.frame(in: .immersiveSpace)))
                    }
                }
            }
        }
    }

    /// In metres in the player's room. Points count downwards.
    private func middle(of box: Rect3D) -> simd_float3 {
        let pointsInAMetre = 1360.0
        return simd_float3(
            Float(box.center.x / pointsInAMetre), Float(-box.center.y / pointsInAMetre),
            Float(box.center.z / pointsInAMetre))
    }
}
