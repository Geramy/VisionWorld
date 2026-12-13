import SwiftUI

/// Paints the options that hang beside a thing in the world.
@MainActor
enum OptionsPainter {
    private static let pixelsPerPoint = 3.0

    static func paint(_ page: VWOptionPage) -> CGImage? {
        let renderer = ImageRenderer(content: OptionsView(page: page))
        renderer.scale = pixelsPerPoint
        let words = [page.title, page.note].filter { !$0.isEmpty }
        AccessibilityNotification.Announcement(words.joined(separator: ". ")).post()
        return renderer.cgImage
    }
}

private struct OptionsView: View {
    let page: VWOptionPage

    var body: some View {
        VStack(spacing: 0) {
            title.frame(height: VWOptionPage.titleHeight)
            if !page.note.isEmpty {
                note.frame(height: VWOptionPage.noteHeight).padding(.top, VWOptionPage.gap)
            }
            ForEach(page.rows.indices, id: \.self) { row in
                OptionRow(row: page.rows[row])
                    .frame(height: VWOptionPage.rowHeight)
                    .padding(.top, VWOptionPage.gap)
            }
        }
        .frame(width: VWOptionPage.width)
        .environment(\.colorScheme, .dark)
    }

    private var title: some View {
        VStack(spacing: 0) {
            Text(verbatim: name).font(.system(size: 26, weight: .semibold))
            if !place.isEmpty {
                Text(verbatim: place).font(.system(size: 18, weight: .medium)).opacity(0.85)
            }
        }
        .lineLimit(1)
        .minimumScaleFactor(0.7)
        .foregroundStyle(.white)
        .padding(.horizontal, 22)
        .padding(.vertical, 4)
        .background(.black.opacity(0.55), in: .capsule)
    }

    /// As large as the rows, and without their rim, as it is nothing to press.
    private var note: some View {
        Text(LocalizedStringKey(page.note))
            .font(.system(size: 26, weight: .semibold))
            .multilineTextAlignment(.center)
            .lineLimit(2)
            .minimumScaleFactor(0.6)
            .foregroundStyle(.white)
            .padding(.horizontal, 16)
            .frame(maxWidth: .infinity, maxHeight: .infinity)
            .background(.black.opacity(0.75), in: .rect(cornerRadius: 20))
    }

    /// People choose their own names, so nothing in them may count as formatting.
    private var name: String {
        Bundle.main.localizedString(forKey: page.title, value: nil, table: nil)
    }

    /// The city and how far it is, which says nothing about one's own place.
    private var place: String {
        let ownPlaceInMetres: Float = 3
        let distance = page.metresAway < ownPlaceInMetres
            ? ""
            : Lengths.distance(metres: Double(page.metresAway))
        return [page.city, distance].filter { !$0.isEmpty }.joined(separator: " · ")
    }
}

/// Looks like the round buttons in the view: dark, with a light rim.
private struct OptionRow: View {
    let row: VWOptionRow

    var body: some View {
        HStack(spacing: 14) {
            Image(systemName: row.symbol).frame(width: 36)
            name.lineLimit(1).minimumScaleFactor(0.6)
            Spacer(minLength: 0)
        }
        .font(.system(size: 26, weight: .semibold))
        .foregroundStyle(.white)
        .padding(.horizontal, 22)
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .background(Color(white: 0.12), in: .capsule)
        .overlay(Capsule().strokeBorder(Color(white: 0.9), lineWidth: 2.5))
    }

    /// Some rows are names that people chose, so nothing in them may count as formatting.
    private var name: Text {
        row.squareMetresWide > 0
            ? Text(verbatim: Lengths.square(metresWide: Double(row.squareMetresWide)))
            : Text(verbatim: Bundle.main.localizedString(forKey: row.name, value: nil, table: nil))
    }
}
