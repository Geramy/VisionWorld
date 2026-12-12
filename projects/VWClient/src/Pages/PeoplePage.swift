import SwiftUI

extension MenuPage {
    static let people = MenuPage(
        "people", title: "People nearby", symbol: "person.2", isOnlyInWorld: true
    ) { PeoplePage() }
}

private struct PeoplePage: View {
    @Environment(Entrance.self) private var entrance

    var body: some View {
        TimelineView(.periodic(from: .now, by: 1)) { _ in
            if entrance.engine.isConnected {
                connected(to: entrance.engine.othersNearby)
            } else {
                ContentUnavailableView(
                    LocalizedStringKey(entrance.engine.connectionText), systemImage: "wifi.slash",
                    description: Text("You see other people here once you are connected."))
            }
        }
    }

    private func connected(to others: Int) -> some View {
        ContentUnavailableView {
            Label(
                others == 0 ? "Nobody is nearby" : "^[\(others) person](inflect: true) nearby",
                systemImage: "person.2")
        } description: {
            Text(others == 0 ? "People appear when you walk closer to them." : "Walk up to them to meet them.")
        }
    }
}
