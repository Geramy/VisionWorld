import SwiftUI

extension MenuPage {
    static let notices = MenuPage(
        "notices", title: "Acknowledgements", symbol: "heart.text.square", isListed: false
    ) { NoticesPage() }
}

/// What others wrote and the app contains, with their licences.
private struct NoticesPage: View {
    private struct Notice: Decodable, Identifiable {
        let name: String
        let version: String
        let licence: String
        let text: String

        var id: String { "\(name) \(version)" }
    }

    @State private var notices: [Notice] = []

    var body: some View {
        List {
            Section {
                ForEach(notices) { notice in
                    DisclosureGroup {
                        Text(verbatim: notice.text)
                            .font(.caption.monospaced())
                            .textSelection(.enabled)
                    } label: {
                        LabeledContent(notice.name, value: notice.licence)
                    }
                }
            } header: {
                Text("This app contains the work of others. Thank you.")
            }
        }
        .task { notices = Self.read() }
    }

    /// cmake/Notices.cmake puts the file into the app.
    private static func read() -> [Notice] {
        guard let file = Bundle.main.url(forResource: "Notices", withExtension: "json"),
            let data = try? Data(contentsOf: file)
        else { return [] }
        return (try? JSONDecoder().decode([Notice].self, from: data)) ?? []
    }
}
