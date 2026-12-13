import SwiftUI

/// Paints what stands on the sign of a waypoint. The glass behind it is drawn with the world.
@MainActor
enum WaypointPainter {
    static func paint(_ sign: VWWaypointSign) -> CGImage? {
        let renderer = ImageRenderer(content: WaypointView(sign: sign))
        renderer.scale = VWWaypointSign.pixelsPerPoint
        return renderer.cgImage
    }
}

private struct WaypointView: View {
    let sign: VWWaypointSign

    var body: some View {
        HStack(spacing: 10) {
            if let arrow = sign.arrow, pointsLeft { chevron(arrow).padding(.leading, 16) }
            VStack(alignment: .leading, spacing: 0) {
                ForEach(sign.places.indices, id: \.self) { index in
                    WaypointLine(place: sign.places[index], others: others(at: index))
                        .frame(height: VWWaypointSign.lineHeight)
                }
            }
            if let arrow = sign.arrow, !pointsLeft { chevron(arrow).padding(.trailing, 16) }
        }
        .foregroundStyle(.white)
        .fixedSize()
        .environment(\.colorScheme, .dark)
    }

    private var pointsLeft: Bool { sign.arrow == "chevron.left" }

    private func chevron(_ name: String) -> some View {
        Image(systemName: name).font(.system(size: 26, weight: .bold))
    }

    private func others(at index: Int) -> Int {
        index == sign.places.count - 1 ? sign.others : 0
    }
}

private struct WaypointLine: View {
    let place: VWWaypointPlace
    /// How many more places follow that are not named.
    let others: Int

    private static let widestName = 300.0

    var body: some View {
        HStack(spacing: 11) {
            Image(systemName: symbol)
                .font(.system(size: 24, weight: .bold))
                .frame(width: 52, height: 52)
                .background(color.gradient, in: .circle)
                .overlay(Circle().strokeBorder(.white, lineWidth: 2))
            VStack(alignment: .leading, spacing: 0) {
                HStack(spacing: 6) {
                    Text(verbatim: name)
                        .lineLimit(1)
                        .truncationMode(.tail)
                        .frame(maxWidth: Self.widestName, alignment: .leading)
                        .fixedSize(horizontal: name.count < 24, vertical: true)
                    if others > 0 {
                        Text(verbatim: "+ \(others)")
                    }
                }
                .font(.system(size: 23, weight: .semibold))
                Text(verbatim: detail).font(.system(size: 18, weight: .medium))
            }
        }
        .padding(.leading, 6)
        .padding(.trailing, 24)
    }

    /// People choose their own names, so nothing in them may count as formatting.
    private var name: String {
        Bundle.main.localizedString(forKey: place.name, value: nil, table: nil)
    }

    private var detail: String {
        let distance = Lengths.distance(metres: Double(place.metresAway))
        return place.city.isEmpty ? distance : String(localized: "in \(place.city) · \(distance)")
    }

    private var symbol: String {
        switch place.kind {
        case .land: "house.fill"
        case .city: "building.2.fill"
        case .group: "person.3.fill"
        case .friend: "person.fill"
        case .start: "flag.fill"
        case .marked: "mappin"
        @unknown default: "mappin"
        }
    }

    /// Land has the colors of the maps.
    private var color: Color {
        switch place.kind {
        case .land, .city: Color(red: 0.49, green: 0.30, blue: 0.86)
        case .group: Color(red: 0.80, green: 0.52, blue: 0.05)
        case .friend: Color(red: 0.13, green: 0.44, blue: 0.87)
        case .start: Color(red: 0.13, green: 0.55, blue: 0.31)
        case .marked: Color(red: 0.84, green: 0.22, blue: 0.20)
        @unknown default: .gray
        }
    }
}
