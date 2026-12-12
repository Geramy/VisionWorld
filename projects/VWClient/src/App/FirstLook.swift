import SwiftUI

/// Asks newcomers once whom they want to look like. They can say it later too, and change
/// more than this in the world, at the page "My avatar".
struct FirstLook: View {
    /// Those with a portrait in this app.
    static let people: [String] = (Bundle.main.urls(forResourcesWithExtension: "jpg", subdirectory: "portraits") ?? [])
        .map { $0.deletingPathExtension().lastPathComponent }
        .sorted()

    /// Nothing for someone who does not want to choose now.
    let choose: (String?) -> Void

    @State private var chosen: String?

    var body: some View {
        VStack(spacing: 20) {
            VStack(spacing: 8) {
                Text("How do you want to look?")
                    .font(.title)
                    .accessibilityAddTraits(.isHeader)
                Text("Others see you like this. You can change it in the world at any time, with your own colors.")
                    .foregroundStyle(.secondary)
                    .fixedSize(horizontal: false, vertical: true)
            }
            ScrollView {
                LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 16), count: 4), spacing: 16) {
                    ForEach(Self.people, id: \.self) { person in
                        portrait(of: person)
                    }
                }
                .padding(4)
            }
            .scrollBounceBehavior(.basedOnSize)
            HStack(spacing: 16) {
                Button("Not now") { choose(nil) }
                Button("Enter like this") { choose(chosen) }
                    .buttonStyle(.borderedProminent)
                    .disabled(chosen == nil)
            }
        }
        .multilineTextAlignment(.center)
        .padding(.horizontal, 40)
        .padding(.vertical, 24)
    }

    private func portrait(of person: String) -> some View {
        Button {
            chosen = person
        } label: {
            Group {
                if let url = Bundle.main.url(forResource: person, withExtension: "jpg", subdirectory: "portraits"),
                   let picture = UIImage(contentsOfFile: url.path) {
                    Image(uiImage: picture).resizable()
                }
            }
            .aspectRatio(0.5, contentMode: .fit)
            .clipShape(.rect(cornerRadius: 16))
            .overlay {
                RoundedRectangle(cornerRadius: 16).strokeBorder(.white, lineWidth: person == chosen ? 4 : 0)
            }
        }
        .buttonStyle(.plain)
        .buttonBorderShape(.roundedRectangle(radius: 16))
        .accessibilityLabel(Text(person.capitalized))
        .accessibilityAddTraits(person == chosen ? .isSelected : [])
    }
}
