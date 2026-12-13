import SwiftUI

/// Pictures of the people that a player can start from. An app may have none.
enum Portraits {
    static let people: [String] = (Bundle.main.urls(forResourcesWithExtension: "jpg", subdirectory: "portraits") ?? [])
        .map { $0.deletingPathExtension().lastPathComponent }
        .sorted()

    static func picture(of person: String) -> Image? {
        guard let url = Bundle.main.url(forResource: person, withExtension: "jpg", subdirectory: "portraits")
        else { return nil }
        #if os(macOS)
        return NSImage(contentsOf: url).map(Image.init(nsImage:))
        #else
        return UIImage(contentsOfFile: url.path).map(Image.init(uiImage:))
        #endif
    }
}

/// Lets the player start from one of the people, by their faces.
struct PortraitGrid: View {
    let people: [String]
    let chosen: String?
    let choose: (String) -> Void

    var body: some View {
        LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 12), count: 4), spacing: 12) {
            ForEach(people, id: \.self) { person in
                Button { choose(person) } label: { portrait(of: person) }
                    .buttonStyle(.plain)
                    .accessibilityLabel(Text(person.capitalized))
                    .accessibilityAddTraits(person == chosen ? .isSelected : [])
            }
        }
    }

    private func portrait(of person: String) -> some View {
        Color.white.opacity(0.12)
            .aspectRatio(1, contentMode: .fit)
            .overlay(alignment: .top) {
                if let picture = Portraits.picture(of: person) {
                    // They show the whole person, and here the upper part is enough.
                    picture.resizable().scaledToFill().scaleEffect(1.5, anchor: .top)
                } else {
                    Text(person.capitalized).padding(.top, 8)
                }
            }
            .clipShape(.rect(cornerRadius: 14))
            .overlay {
                RoundedRectangle(cornerRadius: 14).strokeBorder(.white, lineWidth: person == chosen ? 3 : 0)
            }
            .contentShape(.rect(cornerRadius: 14))
            .lightsUpWhenMeant()
    }
}
