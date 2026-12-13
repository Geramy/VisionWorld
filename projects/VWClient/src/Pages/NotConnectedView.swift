import SwiftUI

/// What a page about other people shows while there are none to meet.
struct NotConnectedView: View {
    @Environment(Entrance.self) private var entrance
    /// What the page is for once there is a connection.
    let about: LocalizedStringKey

    var body: some View {
        ContentUnavailableView(
            LocalizedStringKey(entrance.engine.connectionText),
            systemImage: entrance.server.hasServer ? "wifi.slash" : "figure.walk",
            description: Text(
                entrance.server.hasServer ? about : "This version cannot meet other people yet."))
    }
}
