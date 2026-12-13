import RealityKit
import SwiftUI

/// Trial: hangs the row of buttons before the player, inside a volume that nobody sees.
struct GrownRowVolume: View {
    let care: GrownRowCare
    let press: @MainActor (String) -> Void

    private static let rowName = "Row"

    @Environment(\.physicalMetrics) private var metrics
    @Environment(\.scenePhase) private var scenePhase
    @State private var volume = UUID()
    @State private var hanger = Entity()
    @State private var buttons: [VWGrownButton] = []
    @State private var place: Place?
    @State private var frames: EventSubscription?

    /// Where the volume stands in the player's room, and how large it is.
    private struct Place: Equatable {
        let volumeFromRoom: simd_float4x4
        let halfSize: simd_float3
    }

    var body: some View {
        GeometryReader3D { space in
            RealityView { content, attachments in
                hanger.isEnabled = false
                content.add(hanger)
                if let row = attachments.entity(for: Self.rowName) {
                    hanger.addChild(row)
                }
                frames = content.subscribe(to: SceneEvents.Update.self) { _ in hang() }
            } attachments: {
                Attachment(id: Self.rowName) {
                    GrownRowView(buttons: buttons, pointsPerMetre: metrics.convert(1, from: .meters), press: press)
                }
            }
            .background {
                // Nothing tells when the system has found or changed its place in the room.
                TimelineView(.periodic(from: .now, by: 0.25)) { _ in
                    Color.clear.onChange(of: place(of: space), initial: true) { _, new in place = new }
                }
            }
        }
        .onChange(of: scenePhase, initial: true) {
            care.volume(volume, isShown: scenePhase != .background)
        }
        .onDisappear { care.volume(volume, isShown: false) }
    }

    private func hang() {
        guard let place, care.row.hang(volumeFromRoom: place.volumeFromRoom, halfSize: place.halfSize) else {
            hanger.isEnabled = false
            return
        }
        hanger.transform = Transform(matrix: care.row.place)
        hanger.isEnabled = true
        if buttons != care.row.buttons {
            buttons = care.row.buttons
        }
    }

    /// Nil until the system knows it. Both the room and the volume count in points with y
    /// downwards, the volume from its corner.
    private func place(of space: GeometryProxy3D) -> Place? {
        guard let roomFromVolume = space.transform(in: .immersiveSpace),
            let volumeFromRoom = roomFromVolume.inverse
        else { return nil }
        let metre = metrics.convert(CGFloat(1), from: .meters)
        let down = volumeFromRoom.matrix.columns.1
        // At first it tells of a volume that lies on its back.
        guard down.y > 0.9 else { return nil }
        let half = simd_double3(space.size.width, space.size.height, space.size.depth) / 2
        let flip = simd_double3(1, -1, 1)
        let columns = volumeFromRoom.matrix.columns
        let middle = (columns.3 - half) / metre * flip
        let turned = simd_double4x4(
            simd_double4(columns.0 * flip, 0), simd_double4(-columns.1 * flip, 0),
            simd_double4(columns.2 * flip, 0), simd_double4(middle, 1))
        return Place(volumeFromRoom: simd_float4x4(turned), halfSize: simd_float3(half / metre))
    }
}

extension simd_float4x4 {
    fileprivate init(_ other: simd_double4x4) {
        self.init(
            simd_float4(other.columns.0), simd_float4(other.columns.1), simd_float4(other.columns.2),
            simd_float4(other.columns.3))
    }
}
